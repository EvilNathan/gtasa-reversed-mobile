// Differential A/B wave 15: HUD/UI + Mobile UI remainder --
// every uncovered HUD/UI (686) + Mobile UI (1) ledger symbol
// left after test_hud_core2 / test_hud_weapons / test_hud_fx
// and waves 5-14, minus the honest exclusions below:
// 656 symbols in 82 cases of <=8.
//
// Count (TERAMATI, current tree at HEAD 509dabf, verified
// 9,510/18,265): ledger HUD/UI 1,147 + Mobile UI 7 = 1,154;
// 467 already named in existing DT_TEST lists (including the
// in-flight wave 14 file and modified wave files, read-only,
// so no duplicates with them); 687 uncovered, all `reversed`.
//
// NOT covered here (31 symbols, stay `reversed`): the 28 D0
// deleting dtors (MenuScreen, MainMenuScreen, SettingsScreen,
// ControlsScreen, CharSelectScreen, GameScreen, DisplayScreen,
// LanguageScreen, StatsScreen, BriefScreen, StartGameScreen,
// SaveSelectScreen, DownloadScreen, CloudWaitScreen,
// YesNoScreen, OkScreen, CWidget, CWidgetHelpText x1 each;
// KeyboardControlsScreen, AudioScreen, LoadScreen,
// DeleteScreen, SaveScreen x2 each -- self is a fixture
// buffer, not a heap/pool allocation, so operator
// delete(this) would free the fixture both sides then
// compare; same exclusion as waves 11-14) and the 3 duplicate
// __cxx_global_array_dtor TU statics (same mangled name in
// TouchInterface/WidgetListShop/Radar TUs, not addressable
// by name). D1/D2 dtors and all C1/C2 ctors ARE called.
//
// Strategy: empty-state fixture, no live GL/font/texture.
// Self is a zeroed class-size buffer (VALIDATE_SIZE window;
// largest CWidgetList/CWidgetListShop ~0x12108) with the real
// class vtable where one exists (generic recording vtable
// otherwise): null textures/sprites, alpha/opacity 0, empty
// OSArray/screen-stack/widget arrays, zero counters -- so
// Draw/Render/DrawText/DrawSprite run their empty gates, not
// a live render queue or font buffer. Argument kinds from the
// ledger demangled signatures; static-ness and return kind
// (void/float/CVector2D/CRect/other) from the source/game/HUD
// headers matched by class + name + parameter count (280
// statics incl. 99 free functions; CHud/CRadar/CMenuSystem/
// CTouchInterface/CLoadingScreen/MobileSettings are all-static
// size-1 classes, CMenuManager is the FrontEndMenuManager
// instance). Strings/GXT are empty (""), RwTexture* is
// nullptr, CRGBA by value is alpha 0 (non-trivial type, passed
// by invisible reference -- TERAMATI in Widget.h), scalars
// small (0..2 / bool alternating) so widget/mapping/menu
// indices stay in domain, floats small positive. Generic ABI
// driver as waves 13-14 widened to 16 x-args (widest:
// CMenuSystem::InsertMenu, 15 x-args, 0 s-lanes) / 12 s-lanes
// (widest 8: DrawSprite 4x CVector2D); no entry overflows
// both classes, so stack-arg order is exact. Globals these
// bodies read are reset per side before every call and
// snapshot-compared after it: RsGlobal (1920x1080),
// FrontEndMenuManager, gMobileMenu (+ the mangled
// _Z11gMobileMenu copy the reversed Radar reads, seed-only),
// TheText, TheCamera, AudioEngine, Pads, CTouchInterface
// widget/position/touch arrays (all null widgets, seeded
// positions), CWidget touch statics, CHID instances (null),
// CTimer, CWorld::Players (null ped) + PlayerInFocus,
// MobileSettings::settings, CRadar traces/legend/range/rect,
// CHud zone/vehicle/message statics, CLoadingScreen state;
// resolution is optional per global (missing = zero snapshot
// both sides, shared copy seeded once per side). Entries are
// ordered by risk: plain logic first, then Update/Process/
// callbacks, then Draw/Render/Load/Save/Download/cloud/file
// entries last so a GL/font/file crash there blocks only
// their own cases. Return, self (class-size window), aux
// argument buffer and global snapshots are compared with
// pointer lanes normalised (self/aux/global/vtable lanes);
// ctor/void returns are not compared (wave 11 triage).
//
// Honest scope: empty-state only -- live texture/font/GL
// paths, populated menus/lists, real touch/HID devices, cloud
// saves and file contents are NOT exercised; a body that
// dereferences its null texture/ped/widget unconditionally
// crashes both sides and is recorded per case for triage.
// Globals defined only in the original and not in the reset
// list are shared between sides, so a body mutating one can
// make the second side see mutated state -- recorded as a
// failure for triage, not hidden. Return pointers into
// string literals / texture DB compare by classified lane
// only, so literal-address returns can false-fail.
#include "../framework.h"

#include <cstdlib>
#include <initializer_list>

namespace {

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
uint64_t untag(uint64_t v) { return v & 0x00FFFFFFFFFFFFFFULL; }
bool ptrLike(uint64_t v) {
    v = untag(v);
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}

// Generic widget/screen/HID vtable: every virtual returns 0.
long fakeGeneric(void*) { return 0; }
void* g_genericVtable[128];
struct GenericVtableInit {
    GenericVtableInit() {
        for (auto& s : g_genericVtable)
            s = reinterpret_cast<void*>(&fakeGeneric);
    }
} g_genericVtableInit;

struct Side {
    alignas(1024) unsigned char selfBuf[0x13000];
    alignas(1024) unsigned char auxBuf[0x8000];
    unsigned char globSnap[0x14000];
};

// Reset-and-snapshot globals. seed: 0 zero, 1 RsGlobal screen
// 1920x1080, 2 float 1, 3 int 1000, 4 widget positions[138],
// 5 radar range 100, 6 maxTouches 4, 7 touch anchors[4],
// 8 double 1000, 9 double 0.016, 10 swipe distance 25,
// 11 radar rect, 12 settings names null/values sane (zero).
// snap=false: seed only (the _Z11gMobileMenu alias copy).
struct GlobDef { const char* sym; int size; int seed; bool snap; };
const GlobDef kGlobs[] = {
    {"RsGlobal", 0x20, 1, true},
    {"FrontEndMenuManager", 0x1B60, 0, true},
    {"gMobileMenu", 0xD0, 0, true},
    {"_Z11gMobileMenu", 0xD0, 0, false},
    {"TheText", 0xAB0, 0, true},
    {"TheCamera", 0xDB0, 0, true},
    {"AudioEngine", 0x2F50, 0, true},
    {"Pads", 0x2B0, 0, true},
    {"_ZN15CTouchInterface10m_pWidgetsE", 190 * 8, 0, true},
    {"_ZN15CTouchInterface16m_WidgetPositionE", 138 * 0x10, 4, true},
    {"_ZN15CTouchInterface12m_bTouchDownE", 4, 0, true},
    {"_ZN15CTouchInterface14m_vecCachedPosE", 4 * 8, 0, true},
    {"_ZN15CTouchInterface16m_vecCachedDeltaE", 4 * 8, 0, true},
    {"_ZN15CTouchInterface13m_nMaxTouchesE", 4, 6, true},
    {"_ZN15CTouchInterface12m_bPinchZoomE", 1, 0, true},
    {"_ZN7CWidget21m_pInitialTouchWidgetE", 4 * 8, 0, true},
    {"_ZN7CWidget17m_pReleasedWidgetE", 4 * 8, 0, true},
    {"_ZN7CWidget15m_pSwipedWidgetE", 4 * 8, 0, true},
    {"_ZN7CWidget18m_pPinchZoomWidgetE", 8, 0, true},
    {"_ZN7CWidget16m_vecTouchAnchorE", 4 * 8, 7, true},
    {"_ZN7CWidget7m_fTimeE", 8, 8, true},
    {"_ZN7CWidget14m_fElapsedTimeE", 8, 9, true},
    {"_ZN7CWidget14SWIPE_DISTANCEE", 4, 10, true},
    {"_ZN7CWidget14m_bInsidePauseE", 1, 0, true},
    {"_ZN4CHID11m_pInstanceE", 4 * 8, 0, true},
    {"_ZN4CHID20currentInstanceIndexE", 4, 0, true},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 4, 3, true},
    {"_ZN6CTimer12ms_fTimeStepE", 4, 2, true},
    {"_ZN6CWorld7PlayersE", 0x400, 0, true},
    {"_ZN6CWorld13PlayerInFocusE", 4, 0, true},
    {"_ZN14MobileSettings8settingsE", 37 * 0x28, 12, true},
    {"_ZN14MobileSettings6loadedE", 1, 0, true},
    {"_ZN6CRadar13ms_RadarTraceE", 250 * 0x30, 0, true},
    {"_ZN6CRadar13MapLegendListE", 250 * 2, 0, true},
    {"_ZN6CRadar16MapLegendCounterE", 2, 0, true},
    {"_ZN6CRadar12m_radarRangeE", 4, 5, true},
    {"_ZN6CRadar16vec2DRadarOriginE", 8, 0, true},
    {"_ZN6CRadar11m_radarRectE", 0x10, 11, true},
    {"_ZN4CHud11m_pZoneNameE", 8, 0, true},
    {"_ZN4CHud15m_pLastZoneNameE", 8, 0, true},
    {"_ZN4CHud13m_ZoneToPrintE", 8, 0, true},
    {"_ZN4CHud9m_MessageE", 400 * 2, 0, true},
    {"_ZN4CHud12m_BigMessageE", 8 * 128 * 2, 0, true},
    {"_ZN4CHud11m_ZoneStateE", 4, 0, true},
    {"_ZN4CHud14m_pVehicleNameE", 8, 0, true},
    {"_ZN4CHud21m_pVehicleNameToPrintE", 8, 0, true},
    {"_ZN14CLoadingScreen9m_bActiveE", 1, 0, true},
    {"_ZN14CLoadingScreen14m_bWantToPauseE", 1, 0, true},
    {"_ZN14CLoadingScreen9m_bPausedE", 1, 0, true},
    {"_ZN14CLoadingScreen16m_bForceShutdownE", 1, 0, true},
    {"_ZN14CLoadingScreen11m_aSplashesE", 2 * 8, 0, true},
    {"_ZN14CLoadingScreen9m_bFadingE", 1, 0, true},
    {"_ZN14CLoadingScreen11m_FadeAlphaE", 1, 0, true},
    {"_ZN14CLoadingScreen15m_PercentLoadedE", 4, 0, true},
    {"_ZN14CLoadingScreen16m_LoadingGxtMsg1E", 80 * 2, 0, true},
    {"_ZN14CLoadingScreen16m_LoadingGxtMsg2E", 80 * 2, 0, true},
};

struct Guards {
    Side o, r;
    struct GlobSlot { unsigned char* po = nullptr;
                      unsigned char* pr = nullptr; int off = 0; };
    GlobSlot globs[sizeof kGlobs / sizeof kGlobs[0]];
    int globBytes = 0;
    unsigned char globSavedO[0x14000];
    unsigned char globSavedR[0x14000];
    void installGlobals(dt::Ctx& c) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            GlobSlot& g = globs[i];
            g.po = c.orig<unsigned char*>(kGlobs[i].sym);
            g.pr = c.rev<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = g.pr;
            if (!g.pr) g.pr = g.po;
            g.off = globBytes;
            globBytes += (kGlobs[i].size + 7) & ~7;
            if (g.po) std::memcpy(globSavedO + g.off, g.po, kGlobs[i].size);
            if (g.pr) std::memcpy(globSavedR + g.off, g.pr, kGlobs[i].size);
        }
    }
    void restoreGlobals() {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (globs[i].po)
                std::memcpy(globs[i].po, globSavedO + globs[i].off,
                            kGlobs[i].size);
            if (globs[i].pr && globs[i].pr != globs[i].po)
                std::memcpy(globs[i].pr, globSavedR + globs[i].off,
                            kGlobs[i].size);
        }
    }
    void seedGlobals(bool origSide) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (!p) continue;
            std::memset(p, 0, kGlobs[i].size);
            switch (kGlobs[i].seed) {
            case 1:
                put<int32_t>(p, 8, 1920);
                put<int32_t>(p, 12, 1080);
                break;
            case 2: put<float>(p, 0, 1.0f); break;
            case 3: put<int32_t>(p, 0, 1000); break;
            case 4:
                for (int j = 0; j < 138; ++j) {
                    put<float>(p, j * 0x10, 10.0f + j);
                    put<float>(p, j * 0x10 + 4, 20.0f + 2.0f * j);
                    put<float>(p, j * 0x10 + 8, 30.0f + j);
                    put<float>(p, j * 0x10 + 12, 40.0f + j);
                }
                break;
            case 5: put<float>(p, 0, 100.0f); break;
            case 6: put<int32_t>(p, 0, 4); break;
            case 7:
                for (int j = 0; j < 4; ++j) {
                    put<float>(p, j * 8, 100.0f + 50.0f * j);
                    put<float>(p, j * 8 + 4, 200.0f + 25.0f * j);
                }
                break;
            case 8: put<double>(p, 0, 1000.0); break;
            case 9: put<double>(p, 0, 0.016); break;
            case 10: put<float>(p, 0, 25.0f); break;
            case 11:
                put<float>(p, 0, 0.0f);
                put<float>(p, 4, 100.0f);
                put<float>(p, 8, 100.0f);
                put<float>(p, 12, 0.0f);
                break;
            default: break;
            }
        }
    }
    void snapshotGlobals(bool origSide) {
        Side& s = origSide ? o : r;
        std::memset(s.globSnap, 0, sizeof s.globSnap);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (!kGlobs[i].snap) continue;
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (p)
                std::memcpy(s.globSnap + globs[i].off, p, kGlobs[i].size);
        }
    }
    void resetSide(bool origSide, int iter) {
        Side& s = origSide ? o : r;
        std::memset(s.selfBuf, 0, sizeof s.selfBuf);
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        // Aux layout: +0x000 screen/ped object (generic vtable),
        // +0x400 WidgetPosition, +0x440 CVector2D/CVector slot,
        // +0x480 CRect, +0x4C0 CRGBA (alpha 0), +0x500 out
        // slots, +0x600 string (empty), +0x700 char const**
        // array -> empty strings, +0x800 GXT (empty), +0x900
        // sprite (null texture), +0xA00 generic object,
        // +0x1000.. per-argument slots.
        put<void*>(s.auxBuf, 0, static_cast<void*>(g_genericVtable));
        put<float>(s.auxBuf, 0x400, 100.0f);
        put<float>(s.auxBuf, 0x404, 200.0f);
        put<float>(s.auxBuf, 0x408, 50.0f);
        put<float>(s.auxBuf, 0x40C, 50.0f);
        put<float>(s.auxBuf, 0x440, 100.0f + iter);
        put<float>(s.auxBuf, 0x444, 200.0f);
        put<float>(s.auxBuf, 0x448, 3.0f);
        put<float>(s.auxBuf, 0x480, 0.0f);
        put<float>(s.auxBuf, 0x484, 100.0f);
        put<float>(s.auxBuf, 0x488, 100.0f);
        put<float>(s.auxBuf, 0x48C, 0.0f);
        s.auxBuf[0x4C0] = 255; s.auxBuf[0x4C1] = 255;
        s.auxBuf[0x4C2] = 255; s.auxBuf[0x4C3] = 0; // alpha 0
        for (int j = 0; j < 8; ++j)
            put<void*>(s.auxBuf, 0x700 + j * 8, s.auxBuf + 0x600);
        put<void*>(s.auxBuf, 0x740, nullptr);
        put<void*>(s.auxBuf + 0xA00, 0,
                   static_cast<void*>(g_genericVtable));
        seedGlobals(origSide);
    }
};

// Classify a pointer lane for comparison: offsets inside the
// side buffers / known globals compare equal across sides.
long ptrClass(Guards& g, bool origSide, const void* p) {
    if (!p) return 0;
    const uint64_t v = untag(reinterpret_cast<uint64_t>(p));
    Side& s = origSide ? g.o : g.r;
    const uint64_t self = reinterpret_cast<uint64_t>(s.selfBuf);
    if (v >= self && v < self + sizeof s.selfBuf)
        return 0x100000 + static_cast<long>(v - self);
    const uint64_t aux = reinterpret_cast<uint64_t>(s.auxBuf);
    if (v >= aux && v < aux + sizeof s.auxBuf)
        return 0x200000 + static_cast<long>(v - aux);
    for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
        unsigned char* gp = origSide ? g.globs[i].po : g.globs[i].pr;
        if (!gp) continue;
        const uint64_t base = reinterpret_cast<uint64_t>(gp);
        if (v >= base && v < base + static_cast<uint64_t>(kGlobs[i].size))
            return 0x300000 + static_cast<long>(i * 0x20000 + (v - base));
    }
    if (v == reinterpret_cast<uint64_t>(g_genericVtable))
        return 0x400000;
    return ptrLike(v) ? -1 : static_cast<long>(v);
}

void expectNorm(dt::Ctx& c, Guards& g, const unsigned char* a,
                const unsigned char* b, size_t n, const char* what) {
    static unsigned char x[0x14000], y[0x14000];
    if (n > sizeof x) { c.check(false, "expectNorm too big"); return; }
    std::memcpy(x, a, n);
    std::memcpy(y, b, n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t va, vb;
        std::memcpy(&va, x + off, 8);
        std::memcpy(&vb, y + off, 8);
        const long ca = ptrClass(g, true,
                                 reinterpret_cast<const void*>(va));
        const long cb = ptrClass(g, false,
                                 reinterpret_cast<const void*>(vb));
        if (ca != 0 && ca == cb) {
            std::memset(x + off, 0, 8);
            std::memset(y + off, 0, 8);
        }
    }
    c.expectMem(x, y, n, what);
}

// flags: 1 = static (no self), 16 = void return (return
// register not compared), bits 2-3 = return kind (0 int/ptr,
// 1 float, 2 CVector2D, 3 CRect). win = self compare window
// (class size; 0 for statics). kinds: one char per explicit
// argument -- s empty string, S char const** of empty
// strings, g empty GXT, t RwTexture* nullptr, T RwTexture*&
// lane (nullptr), w WidgetPosition&, x CVector2D/CVector
// ref/ptr slot, q CRect&, r CRGBA ref/ptr (alpha 0), R CRGBA
// by value (invisible ref, alpha 0), e screen object,
// p ped object, d sprite (null texture), a generic aux
// object, y out scalar slot, I small int/enum, B bool,
// F float, W CVector2D by value, V CVector by value,
// Q CRect by value.
struct Entry { const char* sym; const char* vtable;
               const char* kinds; int flags; int win; };
struct Vec2 { float x, y; };
struct Rect4 { float l, t, r, b; };
using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnW = Vec2 (*)(void*, void*, void*, void*, void*, void*,
                     void*, void*, void*, void*, void*, void*,
                     void*, void*, void*, void*,
                     float, float, float, float, float, float,
                     float, float, float, float, float, float);
using FnQ = Rect4 (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);

void runEntry(dt::Ctx& c, const Entry& e, Guards& g) {
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = e.vtable[0] ? c.origFn(e.vtable) : nullptr;
    void* rvt = e.vtable[0] ? c.revFn(e.vtable) : nullptr;
    static const int kSmall[4] = {0, 1, 2, 1};
    for (int iter = 0; iter < 4; ++iter) {
        void* retO = nullptr;
        void* retR = nullptr;
        float fretO = 0, fretR = 0;
        Vec2 wretO{}, wretR{};
        Rect4 qretO{}, qretR{};
        for (int side = 0; side < 2; ++side) {
            const bool origSide = side == 0;
            Side& s = origSide ? g.o : g.r;
            g.resetSide(origSide, iter);
            void* vt = origSide ? ovt : rvt;
            put<void*>(s.selfBuf, 0,
                       vt ? static_cast<unsigned char*>(vt) + 0x10
                          : static_cast<void*>(g_genericVtable));
            void* xa[16] = {};
            float sa[12] = {};
            int xi = 0, si = 0;
            if (!(e.flags & 1)) xa[xi++] = s.selfBuf;
            for (int j = 0; e.kinds[j]; ++j) {
                const char k = e.kinds[j];
                unsigned char* slot = s.auxBuf + 0x1000 + (j & 7) * 0x80;
                switch (k) {
                case 's': xa[xi++] = s.auxBuf + 0x600; break;
                case 'S': xa[xi++] = s.auxBuf + 0x700; break;
                case 'g': xa[xi++] = s.auxBuf + 0x800; break;
                case 't': xa[xi++] = nullptr; break;
                case 'T': xa[xi++] = slot; break; // lane holds nullptr
                case 'w': xa[xi++] = s.auxBuf + 0x400; break;
                case 'x': xa[xi++] = s.auxBuf + 0x440; break;
                case 'q': xa[xi++] = s.auxBuf + 0x480; break;
                case 'r': case 'R': xa[xi++] = s.auxBuf + 0x4C0; break;
                case 'e': case 'p': xa[xi++] = s.auxBuf; break;
                case 'd': xa[xi++] = s.auxBuf + 0x900; break;
                case 'a': xa[xi++] = s.auxBuf + 0xA00; break;
                case 'y': xa[xi++] = s.auxBuf + 0x500 + (j & 7) * 8; break;
                case 'I': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>(kSmall[(iter + j) & 3]));
                          break;
                case 'B': xa[xi++] = reinterpret_cast<void*>(
                              static_cast<uintptr_t>((iter + j) & 1));
                          break;
                case 'F': sa[si++] = 0.5f + 0.25f * (iter + j); break;
                case 'W':
                    sa[si++] = 100.0f + iter + j;
                    sa[si++] = 200.0f + j;
                    break;
                case 'V':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    sa[si++] = 3.0f;
                    break;
                case 'Q':
                    sa[si++] = 0.0f;
                    sa[si++] = 100.0f;
                    sa[si++] = 100.0f;
                    sa[si++] = 0.0f;
                    break;
                default: xa[xi++] = s.auxBuf + 0xA00; break;
                }
            }
            void* fn = origSide ? fnO : fnR;
            const int retKind = (e.flags >> 2) & 3;
            if (e.flags & 16) {
                reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
            } else if (retKind == 1) {
                const float v = reinterpret_cast<FnF>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) fretO = v; else fretR = v;
            } else if (retKind == 2) {
                const Vec2 v = reinterpret_cast<FnW>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) wretO = v; else wretR = v;
            } else if (retKind == 3) {
                const Rect4 v = reinterpret_cast<FnQ>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) qretO = v; else qretR = v;
            } else {
                void* v = reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) retO = v; else retR = v;
            }
            g.snapshotGlobals(origSide);
        }
        if (!(e.flags & 16)) {
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                c.expectF32(fretO, fretR, e.sym);
            } else if (retKind == 2) {
                c.expectF32(wretO.x, wretR.x, e.sym);
                c.expectF32(wretO.y, wretR.y, e.sym);
            } else if (retKind == 3) {
                c.expectF32(qretO.l, qretR.l, e.sym);
                c.expectF32(qretO.t, qretR.t, e.sym);
                c.expectF32(qretO.r, qretR.r, e.sym);
                c.expectF32(qretO.b, qretR.b, e.sym);
            } else {
                c.expectEq<long>(ptrClass(g, true, retO),
                                 ptrClass(g, false, retR), e.sym);
            }
        }
        if (e.win > 0)
            expectNorm(c, g, g.o.selfBuf, g.r.selfBuf,
                       static_cast<size_t>(e.win), e.sym);
        expectNorm(c, g, g.o.auxBuf, g.r.auxBuf, 0x2000, e.sym);
        expectNorm(c, g, g.o.globSnap, g.r.globSnap,
                   static_cast<size_t>(g.globBytes), e.sym);
    }
}

const Entry kEntries[] = {
    {"_Z14AddAmazonFilesb", "", "B", 17, 0}, // AddAmazonFiles(bool)
    {"_Z11AddMenuStat8MenuStati", "", "II", 17, 0}, // AddMenuStat(MenuStat, int)
    {"_Z11BackPressedv", "", "", 1, 0}, // BackPressed()
    {"_Z19CachePlayerControlsv", "", "", 17, 0}, // CachePlayerControls()
    {"_Z18CalculateMapLimitsPfS_S_S_", "", "yyyy", 17, 0}, // CalculateMapLimits(float*, float*, float*, float*)
    {"_Z14DoProfileStatsv", "", "", 17, 0}, // DoProfileStats()
    {"_Z8DownHeldv", "", "", 1, 0}, // DownHeld()
    {"_Z11DownPressedv", "", "", 1, 0}, // DownPressed()
    {"_Z15EnterGameFromSCv", "", "", 17, 0}, // EnterGameFromSC()
    {"_Z19GetTitleSafeFontTopv", "", "", 5, 0}, // GetTitleSafeFontTop()
    {"_Z12IsWideScreenv", "", "", 1, 0}, // IsWideScreen()
    {"_Z8LeftHeldv", "", "", 1, 0}, // LeftHeld()
    {"_Z11LeftPressedv", "", "", 1, 0}, // LeftPressed()
    {"_Z12MenuToScreenRK9CVector2D", "", "x", 9, 0}, // MenuToScreen(CVector2D const&)
    {"_Z23Menu_ApplyAudioSettingsv", "", "", 17, 0}, // Menu_ApplyAudioSettings()
    {"_Z18Menu_ApplyLanguagev", "", "", 17, 0}, // Menu_ApplyLanguage()
    {"_Z21Menu_DontRetryMissionPv", "", "a", 17, 0}, // Menu_DontRetryMission(void*)
    {"_Z18Menu_IsPlayingGameb", "", "B", 1, 0}, // Menu_IsPlayingGame(bool)
    {"_Z12Menu_NewGamev", "", "", 17, 0}, // Menu_NewGame()
    {"_Z13Menu_RateGamePv", "", "a", 17, 0}, // Menu_RateGame(void*)
    {"_Z11Menu_Resumev", "", "", 17, 0}, // Menu_Resume()
    {"_Z17Menu_RetryMissionv", "", "", 17, 0}, // Menu_RetryMission()
    {"_Z24Menu_RetryMissionWrappedPv", "", "a", 17, 0}, // Menu_RetryMissionWrapped(void*)
    {"_Z20Menu_SwitchOffToGamev", "", "", 17, 0}, // Menu_SwitchOffToGame()
    {"_Z21Menu_SwitchOnFromGamev", "", "", 17, 0}, // Menu_SwitchOnFromGame()
    {"_Z21OS_ApplicationPreinitv", "", "", 17, 0}, // OS_ApplicationPreinit()
    {"_Z13PS3MenuActivev", "", "", 1, 0}, // PS3MenuActive()
    {"_Z14PlaceRedMarkerb", "", "B", 17, 0}, // PlaceRedMarker(bool)
    {"_Z14PointerClickedv", "", "", 1, 0}, // PointerClicked()
    {"_Z9RightHeldv", "", "", 1, 0}, // RightHeld()
    {"_Z12RightPressedv", "", "", 1, 0}, // RightPressed()
    {"_Z20SCSetCurrentLangaugePKc", "", "s", 17, 0}, // SCSetCurrentLangauge(char const*)
    {"_Z12ScreenToMenuRK9CVector2D", "", "x", 9, 0}, // ScreenToMenu(CVector2D const&)
    {"_Z14ScrollDownHeldv", "", "", 1, 0}, // ScrollDownHeld()
    {"_Z14ScrollLeftHeldv", "", "", 1, 0}, // ScrollLeftHeld()
    {"_Z15ScrollRightHeldv", "", "", 1, 0}, // ScrollRightHeld()
    {"_Z12ScrollUpHeldv", "", "", 1, 0}, // ScrollUpHeld()
    {"_Z13SelectPressedv", "", "", 1, 0}, // SelectPressed()
    {"_Z16SendLanguageToSCv", "", "", 17, 0}, // SendLanguageToSC()
    {"_Z7SetVertiffffRK5CRGBA", "", "IFFFFr", 17, 0}, // SetVert(int, float, float, float, float, CRGBA const&)
    {"_Z6UpHeldv", "", "", 1, 0}, // UpHeld()
    {"_Z9UpPressedv", "", "", 1, 0}, // UpPressed()
    {"_Z17UseHiDetailPlayerv", "", "", 1, 0}, // UseHiDetailPlayer()
    {"_Z11VectorInBox9CVector2DS_S_", "", "WWW", 1, 0}, // VectorInBox(CVector2D, CVector2D, CVector2D)
    {"_Z11updateUsageb", "", "B", 17, 0}, // updateUsage(bool)
    {"_ZN11AudioScreenC2Ev", "_ZTV11AudioScreen", "", 16, 96}, // AudioScreen::AudioScreen()
    {"_ZN11AudioScreen14RadioSelectionC2Ev", "_ZTVN11AudioScreen14RadioSelectionE", "", 16, 152}, // AudioScreen::RadioSelection::RadioSelection()
    {"_ZN11AudioScreen14RadioSelectionD2Ev", "_ZTVN11AudioScreen14RadioSelectionE", "", 16, 152}, // AudioScreen::RadioSelection::~RadioSelection()
    {"_ZN11BriefScreenC2Ev", "_ZTV11BriefScreen", "", 16, 112}, // BriefScreen::BriefScreen()
    {"_ZN11BriefScreen18ComputeTotalHeightEv", "_ZTV11BriefScreen", "", 4, 112}, // BriefScreen::ComputeTotalHeight()
    {"_ZN14CAdjustableHUDC1Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::CAdjustableHUD()
    {"_ZN14CAdjustableHUDC2Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::CAdjustableHUD()
    {"_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df", "_ZTV14CAdjustableHUD", "xF", 16, 1352}, // CAdjustableHUD::ConstrainToDraggableRegion(CVector2D&, float)
    {"_ZN14CAdjustableHUD16GetTopAreaHeightEv", "_ZTV14CAdjustableHUD", "", 4, 1352}, // CAdjustableHUD::GetTopAreaHeight()
    {"_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_", "_ZTV14CAdjustableHUD", "xFx", 0, 1352}, // CAdjustableHUD::IsValidPosition(CVector2D const&, float, CVector2D*)
    {"_ZN14CAdjustableHUDD1Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::~CAdjustableHUD()
    {"_ZN14CAdjustableHUDD2Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::~CAdjustableHUD()
    {"_ZN4CHIDC2Ev", "_ZTV4CHID", "", 16, 8}, // CHID::CHID()
    {"_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_", "_ZTV4CHID", "sIxx", 1, 0}, // CHID::GetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)
    {"_ZN4CHID12GetInputTypeEv", "_ZTV4CHID", "", 1, 0}, // CHID::GetInputType()
    {"_ZN4CHID16GetMappingByNameEPKc", "_ZTV4CHID", "s", 1, 0}, // CHID::GetMappingByName(char const*)
    {"_ZN4CHID16GetMappingWeightE10HIDMapping", "_ZTV4CHID", "I", 5, 0}, // CHID::GetMappingWeight(HIDMapping)
    {"_ZN4CHID10ImplementsE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::Implements(HIDMapping)
    {"_ZN4CHID14IsDoubleTappedE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsDoubleTapped(HIDMapping)
    {"_ZN4CHID13IsJustPressedE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsJustPressed(HIDMapping)
    {"_ZN4CHID9IsPressedE10HIDMappingPf", "_ZTV4CHID", "Iy", 1, 0}, // CHID::IsPressed(HIDMapping, float*)
    {"_ZN4CHID17IsPressedNegativeE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsPressedNegative(HIDMapping)
    {"_ZN4CHID17IsPressedPositiveE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsPressedPositive(HIDMapping)
    {"_ZN4CHID10IsReleasedE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsReleased(HIDMapping)
    {"_ZN4CHID18IsReleasedNegativeE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsReleasedNegative(HIDMapping)
    {"_ZN4CHID18IsReleasedPositiveE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsReleasedPositive(HIDMapping)
    {"_ZN4CHID15MappingIsAnalogE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::MappingIsAnalog(HIDMapping)
    {"_ZN4CHID8ReplacesE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::Replaces(HIDMapping)
    {"_ZN4CHID27Use360ClassicVitalStatsHackEv", "_ZTV4CHID", "", 1, 0}, // CHID::Use360ClassicVitalStatsHack()
    {"_ZN12CHIDJoystick10AddMappingEi10HIDMapping", "_ZTV12CHIDJoystick", "II", 16, 40}, // CHIDJoystick::AddMapping(int, HIDMapping)
    {"_ZN12CHIDJoystickC2EPKc", "_ZTV12CHIDJoystick", "s", 16, 40}, // CHIDJoystick::CHIDJoystick(char const*)
    {"_ZN12CHIDJoystick25InternalCacheAnalogValuesEj", "_ZTV12CHIDJoystick", "I", 16, 40}, // CHIDJoystick::InternalCacheAnalogValues(unsigned int)
    {"_ZN12CHIDJoystick21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_", "_ZTV12CHIDJoystick", "sIxx", 0, 40}, // CHIDJoystick::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)
    {"_ZN12CHIDJoystick22InternalIsDoubleTappedE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsDoubleTapped(HIDMapping)
    {"_ZN12CHIDJoystick21InternalIsJustPressedE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsJustPressed(HIDMapping)
    {"_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf", "_ZTV12CHIDJoystick", "Iy", 0, 40}, // CHIDJoystick::InternalIsPressed(HIDMapping, float*)
    {"_ZN12CHIDJoystick18InternalIsReleasedE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsReleased(HIDMapping)
    {"_ZN12CHIDJoystick26InternalIsReleasedPositiveE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsReleasedPositive(HIDMapping)
    {"_ZN12CHIDJoystick16InternalReplacesE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalReplaces(HIDMapping)
    {"_ZN18CHIDJoystickAmazonC1EPKc", "_ZTV18CHIDJoystickAmazon", "s", 16, 40}, // CHIDJoystickAmazon::CHIDJoystickAmazon(char const*)
    {"_ZN18CHIDJoystickAmazonC2EPKc", "_ZTV18CHIDJoystickAmazon", "s", 16, 40}, // CHIDJoystickAmazon::CHIDJoystickAmazon(char const*)
    {"_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV18CHIDJoystickAmazon", "sIB", 12, 40}, // CHIDJoystickAmazon::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN21CHIDJoystickAndroidTVC1EPKc", "_ZTV21CHIDJoystickAndroidTV", "s", 16, 40}, // CHIDJoystickAndroidTV::CHIDJoystickAndroidTV(char const*)
    {"_ZN21CHIDJoystickAndroidTVC2EPKc", "_ZTV21CHIDJoystickAndroidTV", "s", 16, 40}, // CHIDJoystickAndroidTV::CHIDJoystickAndroidTV(char const*)
    {"_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV21CHIDJoystickAndroidTV", "sIB", 12, 40}, // CHIDJoystickAndroidTV::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN23CHIDJoystickIOSExtendedC1EPKc", "_ZTV23CHIDJoystickIOSExtended", "s", 16, 40}, // CHIDJoystickIOSExtended::CHIDJoystickIOSExtended(char const*)
    {"_ZN23CHIDJoystickIOSExtendedC2EPKc", "_ZTV23CHIDJoystickIOSExtended", "s", 16, 40}, // CHIDJoystickIOSExtended::CHIDJoystickIOSExtended(char const*)
    {"_ZN21CHIDJoystickIOSSimpleC1EPKc", "_ZTV21CHIDJoystickIOSSimple", "s", 16, 40}, // CHIDJoystickIOSSimple::CHIDJoystickIOSSimple(char const*)
    {"_ZN21CHIDJoystickIOSSimpleC2EPKc", "_ZTV21CHIDJoystickIOSSimple", "s", 16, 40}, // CHIDJoystickIOSSimple::CHIDJoystickIOSSimple(char const*)
    {"_ZN22CHIDJoystickMogaPocketC1EPKc", "_ZTV22CHIDJoystickMogaPocket", "s", 16, 40}, // CHIDJoystickMogaPocket::CHIDJoystickMogaPocket(char const*)
    {"_ZN22CHIDJoystickMogaPocketC2EPKc", "_ZTV22CHIDJoystickMogaPocket", "s", 16, 40}, // CHIDJoystickMogaPocket::CHIDJoystickMogaPocket(char const*)
    {"_ZN19CHIDJoystickMogaProC1EPKc", "_ZTV19CHIDJoystickMogaPro", "s", 16, 40}, // CHIDJoystickMogaPro::CHIDJoystickMogaPro(char const*)
    {"_ZN19CHIDJoystickMogaProC2EPKc", "_ZTV19CHIDJoystickMogaPro", "s", 16, 40}, // CHIDJoystickMogaPro::CHIDJoystickMogaPro(char const*)
    {"_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV19CHIDJoystickMogaPro", "sIB", 12, 40}, // CHIDJoystickMogaPro::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN15CHIDJoystickPS3C1EPKc", "_ZTV15CHIDJoystickPS3", "s", 16, 40}, // CHIDJoystickPS3::CHIDJoystickPS3(char const*)
    {"_ZN15CHIDJoystickPS3C2EPKc", "_ZTV15CHIDJoystickPS3", "s", 16, 40}, // CHIDJoystickPS3::CHIDJoystickPS3(char const*)
    {"_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb", "_ZTV15CHIDJoystickPS3", "sIB", 12, 40}, // CHIDJoystickPS3::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN19CHIDJoystickXbox360C1EPKc", "_ZTV19CHIDJoystickXbox360", "s", 16, 40}, // CHIDJoystickXbox360::CHIDJoystickXbox360(char const*)
    {"_ZN19CHIDJoystickXbox360C2EPKc", "_ZTV19CHIDJoystickXbox360", "s", 16, 40}, // CHIDJoystickXbox360::CHIDJoystickXbox360(char const*)
    {"_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb", "_ZTV19CHIDJoystickXbox360", "sIB", 12, 40}, // CHIDJoystickXbox360::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN27CHIDJoystickXbox360StandardC1EPKc", "_ZTV27CHIDJoystickXbox360Standard", "s", 16, 40}, // CHIDJoystickXbox360Standard::CHIDJoystickXbox360Standard(char const*)
    {"_ZN27CHIDJoystickXbox360StandardC2EPKc", "_ZTV27CHIDJoystickXbox360Standard", "s", 16, 40}, // CHIDJoystickXbox360Standard::CHIDJoystickXbox360Standard(char const*)
    {"_ZN27CHIDJoystickXbox360Standard18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV27CHIDJoystickXbox360Standard", "sIB", 12, 40}, // CHIDJoystickXbox360Standard::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN12CHIDKeyboard10AddMappingE13OSKeyboardKey10HIDMappingb12MouseButtons", "_ZTV12CHIDKeyboard", "IIBI", 16, 2440}, // CHIDKeyboard::AddMapping(OSKeyboardKey, HIDMapping, bool, MouseButtons)
    {"_ZN12CHIDKeyboardC2EPKc", "_ZTV12CHIDKeyboard", "s", 16, 2440}, // CHIDKeyboard::CHIDKeyboard(char const*)
    {"_ZN12CHIDKeyboard25InternalCacheAnalogValuesEj", "_ZTV12CHIDKeyboard", "I", 16, 2440}, // CHIDKeyboard::InternalCacheAnalogValues(unsigned int)
    {"_ZN12CHIDKeyboard21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_", "_ZTV12CHIDKeyboard", "sIxx", 0, 2440}, // CHIDKeyboard::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)
    {"_ZN12CHIDKeyboard22InternalIsDoubleTappedE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalIsDoubleTapped(HIDMapping)
    {"_ZN12CHIDKeyboard21InternalIsJustPressedE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalIsJustPressed(HIDMapping)
    {"_ZN12CHIDKeyboard17InternalIsPressedE10HIDMappingPf", "_ZTV12CHIDKeyboard", "Iy", 0, 2440}, // CHIDKeyboard::InternalIsPressed(HIDMapping, float*)
    {"_ZN12CHIDKeyboard18InternalIsReleasedE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalIsReleased(HIDMapping)
    {"_ZN12CHIDKeyboard16InternalReplacesE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalReplaces(HIDMapping)
    {"_ZN14CHIDKeyboardPCC1EPKc", "_ZTV14CHIDKeyboardPC", "s", 16, 2440}, // CHIDKeyboardPC::CHIDKeyboardPC(char const*)
    {"_ZN14CHIDKeyboardPCC2EPKc", "_ZTV14CHIDKeyboardPC", "s", 16, 2440}, // CHIDKeyboardPC::CHIDKeyboardPC(char const*)
    {"_ZN14CHIDKeyboardPC17DoDefaultMappingsEv", "_ZTV14CHIDKeyboardPC", "", 16, 2440}, // CHIDKeyboardPC::DoDefaultMappings()
    {"_ZN14CLoadingScreen16DoPCScreenChangeEjj", "_ZTV14CLoadingScreen", "II", 17, 0}, // CLoadingScreen::DoPCScreenChange(unsigned int, unsigned int)
    {"_ZN14CLoadingScreen12GetClockTimeEb", "_ZTV14CLoadingScreen", "B", 5, 0}, // CLoadingScreen::GetClockTime(bool)
    {"_ZN12CMenuManager21AdditionalOptionInputEPhS0_", "_ZTV12CMenuManager", "aa", 16, 7008}, // CMenuManager::AdditionalOptionInput(unsigned char*, unsigned char*)
    {"_ZN12CMenuManagerC1Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::CMenuManager()
    {"_ZN12CMenuManagerC2Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::CMenuManager()
    {"_ZN12CMenuManager18CentreMousePointerEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::CentreMousePointer()
    {"_ZN12CMenuManager14ChangeLanguageEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::ChangeLanguage(signed char)
    {"_ZN12CMenuManager22GetNumberOfMenuOptionsEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::GetNumberOfMenuOptions()
    {"_ZN12CMenuManager18HasLanguageChangedEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::HasLanguageChanged()
    {"_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_", "_ZTV12CMenuManager", "Iss", 16, 7008}, // CMenuManager::JumpToGenericMessageScreen(signed char, char const*, char const*)
    {"_ZN12CMenuManager13MessageScreenEPcbb", "_ZTV12CMenuManager", "sBB", 16, 7008}, // CMenuManager::MessageScreen(char*, bool, bool)
    {"_ZN12CMenuManager10PrintBriefEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintBrief()
    {"_ZN12CMenuManager21PrintRadioStationListEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintRadioStationList()
    {"_ZN12CMenuManager10PrintStatsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintStats()
    {"_ZN12CMenuManager23RedefineScreenUserInputEPhS0_", "_ZTV12CMenuManager", "aa", 16, 7008}, // CMenuManager::RedefineScreenUserInput(unsigned char*, unsigned char*)
    {"_ZN12CMenuManager19ScrollRadioStationsEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::ScrollRadioStations(signed char)
    {"_ZN12CMenuManager21SetDefaultPreferencesEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SetDefaultPreferences(signed char)
    {"_ZN12CMenuManager13SetHelperTextEi", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SetHelperText(int)
    {"_ZN12CMenuManager18SmallMessageScreenEPKc", "_ZTV12CMenuManager", "s", 16, 7008}, // CMenuManager::SmallMessageScreen(char const*)
    {"_ZN12CMenuManager8StretchXEf", "_ZTV12CMenuManager", "F", 4, 7008}, // CMenuManager::StretchX(float)
    {"_ZN12CMenuManager8StretchYEf", "_ZTV12CMenuManager", "F", 4, 7008}, // CMenuManager::StretchY(float)
    {"_ZN12CMenuManager17SwapTexturesRoundEh", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SwapTexturesRound(unsigned char)
    {"_ZN12CMenuManager18SwitchMenuOnAndOffEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SwitchMenuOnAndOff()
    {"_ZN12CMenuManager17SwitchToNewScreenEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SwitchToNewScreen(signed char)
    {"_ZN12CMenuManager9UserInputEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::UserInput()
    {"_ZN12CMenuManagerD1Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::~CMenuManager()
    {"_ZN12CMenuManagerD2Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::~CMenuManager()
    {"_ZN11CMenuSystem22FillGridWithCarColoursEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::FillGridWithCarColours(unsigned char)
    {"_ZN11CMenuSystem21FindCarColourFromGridEhh", "_ZTV11CMenuSystem", "II", 1, 0}, // CMenuSystem::FindCarColourFromGrid(unsigned char, unsigned char)
    {"_ZN11CMenuSystem20GetCarColourFromGridEhh", "_ZTV11CMenuSystem", "II", 1, 0}, // CMenuSystem::GetCarColourFromGrid(unsigned char, unsigned char)
    {"_ZN11CMenuSystem15GetMenuPositionEhPfS0_", "_ZTV11CMenuSystem", "Iyy", 17, 0}, // CMenuSystem::GetMenuPosition(unsigned char, float*, float*)
    {"_ZN11CMenuSystem16HighlightOneItemEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::HighlightOneItem(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem5InputEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::Input(unsigned char)
    {"_ZN11CMenuSystem13InputGridMenuEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::InputGridMenu(unsigned char)
    {"_ZN11CMenuSystem17InputStandardMenuEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::InputStandardMenu(unsigned char)
    {"_ZN11CMenuSystem17IsCarColourInGridEhh", "_ZTV11CMenuSystem", "II", 1, 0}, // CMenuSystem::IsCarColourInGrid(unsigned char, unsigned char)
    {"_ZN11CMenuSystem17SetActiveMenuItemEha", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::SetActiveMenuItem(unsigned char, signed char)
    {"_ZN11CMenuSystem15SetColumnHeaderEhhPc", "_ZTV11CMenuSystem", "IIs", 17, 0}, // CMenuSystem::SetColumnHeader(unsigned char, unsigned char, char*)
    {"_ZN11CMenuSystem20SetColumnOrientationEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::SetColumnOrientation(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem14SetColumnWidthEhht", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::SetColumnWidth(unsigned char, unsigned char, unsigned short)
    {"_ZN11CMenuSystem12SetDPadInputEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::SetDPadInput(unsigned char, unsigned char)
    {"_ZN11CMenuSystem20SetHeaderOrientationEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::SetHeaderOrientation(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem13SwitchOffMenuEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::SwitchOffMenu(unsigned char)
    {"_ZN6CRadar26SetMapCentreToPlayerCoordsEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::SetMapCentreToPlayerCoords()
    {"_ZN6CRadar18SetupAirstripBlipsEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::SetupAirstripBlips()
    {"_ZN5CTextC1Ev", "_ZTV5CText", "", 16, 2736}, // CText::CText()
    {"_ZN5CTextC2Ev", "_ZTV5CText", "", 16, 2736}, // CText::CText()
    {"_ZN5CTextD1Ev", "_ZTV5CText", "", 16, 2736}, // CText::~CText()
    {"_ZN5CTextD2Ev", "_ZTV5CText", "", 16, 2736}, // CText::~CText()
    {"_ZN15CTouchInterface11DebugReloadEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::DebugReload()
    {"_ZN15CTouchInterface18SetupLayoutObjectsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::SetupLayoutObjects()
    {"_ZN15CTouchInterface17SetupSteeringModeEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::SetupSteeringMode()
    {"_ZN15CTouchInterface12VisualizeAllEb", "_ZTV15CTouchInterface", "B", 17, 0}, // CTouchInterface::VisualizeAll(bool)
    {"_ZN7CWidget9VisualizeEv", "_ZTV7CWidget", "", 16, 168}, // CWidget::Visualize()
    {"_ZN21CWidgetButtonAnimatedD2Ev", "_ZTV21CWidgetButtonAnimated", "", 16, 496}, // CWidgetButtonAnimated::~CWidgetButtonAnimated()
    {"_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition", "_ZTV21CWidgetButtonEnterCar", "sw", 16, 224}, // CWidgetButtonEnterCar::CWidgetButtonEnterCar(char const*, WidgetPosition const&)
    {"_ZN21CWidgetButtonEnterCarC2EPKcRK14WidgetPosition", "_ZTV21CWidgetButtonEnterCar", "sw", 16, 224}, // CWidgetButtonEnterCar::CWidgetButtonEnterCar(char const*, WidgetPosition const&)
    {"_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori", "_ZTV21CWidgetButtonEnterCar", "IIBxI", 16, 224}, // CWidgetButtonEnterCar::SetEnterCarVehicleType(int, int, bool, CVector const&, int)
    {"_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition", "_ZTV23CWidgetButtonHydraulics", "sw", 16, 240}, // CWidgetButtonHydraulics::CWidgetButtonHydraulics(char const*, WidgetPosition const&)
    {"_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition", "_ZTV23CWidgetButtonHydraulics", "sw", 16, 240}, // CWidgetButtonHydraulics::CWidgetButtonHydraulics(char const*, WidgetPosition const&)
    {"_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition", "_ZTV19CWidgetButtonSprint", "sw", 16, 200}, // CWidgetButtonSprint::CWidgetButtonSprint(char const*, WidgetPosition const&)
    {"_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition", "_ZTV19CWidgetButtonSprint", "sw", 16, 200}, // CWidgetButtonSprint::CWidgetButtonSprint(char const*, WidgetPosition const&)
    {"_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition", "_ZTV17CWidgetButtonSwim", "sw", 16, 200}, // CWidgetButtonSwim::CWidgetButtonSwim(char const*, WidgetPosition const&)
    {"_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition", "_ZTV17CWidgetButtonSwim", "sw", 16, 200}, // CWidgetButtonSwim::CWidgetButtonSwim(char const*, WidgetPosition const&)
    {"_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition", "_ZTV15CWidgetHelpText", "sw", 16, 8408}, // CWidgetHelpText::CWidgetHelpText(char const*, WidgetPosition const&)
    {"_ZN15CWidgetHelpTextC2EPKcRK14WidgetPosition", "_ZTV15CWidgetHelpText", "sw", 16, 8408}, // CWidgetHelpText::CWidgetHelpText(char const*, WidgetPosition const&)
    {"_ZN15CWidgetHelpText18ConditionSatisfiedEj", "_ZTV15CWidgetHelpText", "I", 17, 0}, // CWidgetHelpText::ConditionSatisfied(unsigned int)
    {"_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj", "_ZTV15CWidgetHelpText", "I", 16, 8408}, // CWidgetHelpText::ConditionSatisfiedInstance(unsigned int)
    {"_ZN15CWidgetHelpText12SetFontPropsEPt", "_ZTV15CWidgetHelpText", "g", 0, 8408}, // CWidgetHelpText::SetFontProps(unsigned short*)
    {"_ZN15CWidgetHelpText11UseTopStyleEv", "_ZTV15CWidgetHelpText", "", 0, 8408}, // CWidgetHelpText::UseTopStyle()
    {"_ZN15CWidgetHelpText9VisualizeEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::Visualize()
    {"_ZN15CWidgetHelpTextD1Ev", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::~CWidgetHelpText()
    {"_ZN15CWidgetHelpTextD2Ev", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::~CWidgetHelpText()
    {"_ZN11CWidgetList7AddItemEPKcS1_", "_ZTV11CWidgetList", "ss", 16, 73992}, // CWidgetList::AddItem(char const*, char const*)
    {"_ZN11CWidgetList15AlphabetizeSortEPKvS1_", "_ZTV11CWidgetList", "aa", 1, 0}, // CWidgetList::AlphabetizeSort(void const*, void const*)
    {"_ZN11CWidgetList11AlphebetizeEPPKci", "_ZTV11CWidgetList", "SI", 16, 73992}, // CWidgetList::Alphebetize(char const**, int)
    {"_ZN11CWidgetListC2EPKcRK14WidgetPositionPS1_ibbb", "_ZTV11CWidgetList", "swSIBBB", 16, 73992}, // CWidgetList::CWidgetList(char const*, WidgetPosition const&, char const**, int, bool, bool, bool)
    {"_ZN11CWidgetList15GetAlphaAtIndexEi", "_ZTV11CWidgetList", "I", 4, 73992}, // CWidgetList::GetAlphaAtIndex(int)
    {"_ZN11CWidgetList16GetSelectedEntryEPc", "_ZTV11CWidgetList", "s", 0, 73992}, // CWidgetList::GetSelectedEntry(char*)
    {"_ZN11CWidgetList10IsReleasedEP9CVector2D", "_ZTV11CWidgetList", "x", 0, 73992}, // CWidgetList::IsReleased(CVector2D*)
    {"_ZN11CWidgetList12IsSwipedLeftEv", "_ZTV11CWidgetList", "", 0, 73992}, // CWidgetList::IsSwipedLeft()
    {"_ZN11CWidgetList13IsSwipedRightEv", "_ZTV11CWidgetList", "", 0, 73992}, // CWidgetList::IsSwipedRight()
    {"_ZN11CWidgetList15ShrinkTextToFitEf", "_ZTV11CWidgetList", "F", 16, 73992}, // CWidgetList::ShrinkTextToFit(float)
    {"_ZN11CWidgetList9VisualizeEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::Visualize()
    {"_ZN15CWidgetListShop7AddItemEPKcS1_", "_ZTV15CWidgetListShop", "ss", 16, 74256}, // CWidgetListShop::AddItem(char const*, char const*)
    {"_ZN15CWidgetListShop11AssignImageEi", "_ZTV15CWidgetListShop", "I", 16, 74256}, // CWidgetListShop::AssignImage(int)
    {"_ZN15CWidgetListShop12AssignImagesEv", "_ZTV15CWidgetListShop", "", 16, 74256}, // CWidgetListShop::AssignImages()
    {"_ZN15CWidgetListShopC1EPKcS1_RK14WidgetPositionPS1_ib", "_ZTV15CWidgetListShop", "sswSIB", 16, 74256}, // CWidgetListShop::CWidgetListShop(char const*, char const*, WidgetPosition const&, char const**, int, bool)
    {"_ZN15CWidgetListShopC2EPKcS1_RK14WidgetPositionPS1_ib", "_ZTV15CWidgetListShop", "sswSIB", 16, 74256}, // CWidgetListShop::CWidgetListShop(char const*, char const*, WidgetPosition const&, char const**, int, bool)
    {"_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition", "_ZTV17CWidgetPlayerInfo", "sw", 16, 216}, // CWidgetPlayerInfo::CWidgetPlayerInfo(char const*, WidgetPosition const&)
    {"_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition", "_ZTV17CWidgetPlayerInfo", "sw", 16, 216}, // CWidgetPlayerInfo::CWidgetPlayerInfo(char const*, WidgetPosition const&)
    {"_ZN17CWidgetPlayerInfo21CoordsAreInsideWidgetERK9CVector2Db", "_ZTV17CWidgetPlayerInfo", "xB", 0, 216}, // CWidgetPlayerInfo::CoordsAreInsideWidget(CVector2D const&, bool)
    {"_ZN17CWidgetPlayerInfo10IsHeldDownEv", "_ZTV17CWidgetPlayerInfo", "", 0, 216}, // CWidgetPlayerInfo::IsHeldDown()
    {"_ZN17CWidgetPlayerInfo12IsSwipedLeftEv", "_ZTV17CWidgetPlayerInfo", "", 0, 216}, // CWidgetPlayerInfo::IsSwipedLeft()
    {"_ZN17CWidgetPlayerInfo13IsSwipedRightEv", "_ZTV17CWidgetPlayerInfo", "", 0, 216}, // CWidgetPlayerInfo::IsSwipedRight()
    {"_ZN12CWidgetRadarC1EPKcRK14WidgetPosition", "_ZTV12CWidgetRadar", "sw", 16, 176}, // CWidgetRadar::CWidgetRadar(char const*, WidgetPosition const&)
    {"_ZN12CWidgetRadarC2EPKcRK14WidgetPosition", "_ZTV12CWidgetRadar", "sw", 16, 176}, // CWidgetRadar::CWidgetRadar(char const*, WidgetPosition const&)
    {"_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping", "_ZTV24CWidgetRegionArcadeStick", "swII", 16, 176}, // CWidgetRegionArcadeStick::CWidgetRegionArcadeStick(char const*, WidgetPosition const&, int, HIDMapping)
    {"_ZN24CWidgetRegionArcadeStickC2EPKcRK14WidgetPositioni10HIDMapping", "_ZTV24CWidgetRegionArcadeStick", "swII", 16, 176}, // CWidgetRegionArcadeStick::CWidgetRegionArcadeStick(char const*, WidgetPosition const&, int, HIDMapping)
    {"_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition", "_ZTV24CWidgetRegionDriveHybrid", "sw", 16, 184}, // CWidgetRegionDriveHybrid::CWidgetRegionDriveHybrid(char const*, WidgetPosition const&)
    {"_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition", "_ZTV24CWidgetRegionDriveHybrid", "sw", 16, 184}, // CWidgetRegionDriveHybrid::CWidgetRegionDriveHybrid(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionFlick", "sw", 16, 176}, // CWidgetRegionFlick::CWidgetRegionFlick(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionFlick", "sw", 16, 176}, // CWidgetRegionFlick::CWidgetRegionFlick(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionGang", "sw", 16, 200}, // CWidgetRegionGang::CWidgetRegionGang(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionGang", "sw", 16, 200}, // CWidgetRegionGang::CWidgetRegionGang(char const*, WidgetPosition const&)
    {"_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition", "_ZTV23CWidgetRegionHydraulics", "sw", 16, 240}, // CWidgetRegionHydraulics::CWidgetRegionHydraulics(char const*, WidgetPosition const&)
    {"_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition", "_ZTV23CWidgetRegionHydraulics", "sw", 16, 240}, // CWidgetRegionHydraulics::CWidgetRegionHydraulics(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionLook", "sw", 16, 168}, // CWidgetRegionLook::CWidgetRegionLook(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionLook", "sw", 16, 168}, // CWidgetRegionLook::CWidgetRegionLook(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionMove", "sw", 16, 200}, // CWidgetRegionMove::CWidgetRegionMove(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionMove", "sw", 16, 200}, // CWidgetRegionMove::CWidgetRegionMove(char const*, WidgetPosition const&)
    {"_ZN25CWidgetRegionRhythmSelectC1EPKcRK14WidgetPosition", "_ZTV25CWidgetRegionRhythmSelect", "sw", 16, 272}, // CWidgetRegionRhythmSelect::CWidgetRegionRhythmSelect(char const*, WidgetPosition const&)
    {"_ZN25CWidgetRegionRhythmSelectC2EPKcRK14WidgetPosition", "_ZTV25CWidgetRegionRhythmSelect", "sw", 16, 272}, // CWidgetRegionRhythmSelect::CWidgetRegionRhythmSelect(char const*, WidgetPosition const&)
    {"_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition", "_ZTV19CWidgetRegionSprint", "sw", 16, 192}, // CWidgetRegionSprint::CWidgetRegionSprint(char const*, WidgetPosition const&)
    {"_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition", "_ZTV19CWidgetRegionSprint", "sw", 16, 192}, // CWidgetRegionSprint::CWidgetRegionSprint(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionSteer", "sw", 16, 192}, // CWidgetRegionSteer::CWidgetRegionSteer(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionSteer", "sw", 16, 192}, // CWidgetRegionSteer::CWidgetRegionSteer(char const*, WidgetPosition const&)
    {"_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition", "_ZTV30CWidgetRegionSteeringSelection", "sw", 16, 304}, // CWidgetRegionSteeringSelection::CWidgetRegionSteeringSelection(char const*, WidgetPosition const&)
    {"_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition", "_ZTV30CWidgetRegionSteeringSelection", "sw", 16, 304}, // CWidgetRegionSteeringSelection::CWidgetRegionSteeringSelection(char const*, WidgetPosition const&)
    {"_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition", "_ZTV33CWidgetRegionTouchLayoutSelection", "sw", 16, 280}, // CWidgetRegionTouchLayoutSelection::CWidgetRegionTouchLayoutSelection(char const*, WidgetPosition const&)
    {"_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition", "_ZTV33CWidgetRegionTouchLayoutSelection", "sw", 16, 280}, // CWidgetRegionTouchLayoutSelection::CWidgetRegionTouchLayoutSelection(char const*, WidgetPosition const&)
    {"_ZN13CWidgetReplayC1EPKcRK14WidgetPosition", "_ZTV13CWidgetReplay", "sw", 16, 192}, // CWidgetReplay::CWidgetReplay(char const*, WidgetPosition const&)
    {"_ZN13CWidgetReplayC2EPKcRK14WidgetPosition", "_ZTV13CWidgetReplay", "sw", 16, 192}, // CWidgetReplay::CWidgetReplay(char const*, WidgetPosition const&)
    {"_ZN19CWidgetRouletteSpinC1Ev", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::CWidgetRouletteSpin()
    {"_ZN19CWidgetRouletteSpinC2Ev", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::CWidgetRouletteSpin()
    {"_ZN19CWidgetRouletteSpin15SetWidgetValue2Eff", "_ZTV19CWidgetRouletteSpin", "FF", 16, 184}, // CWidgetRouletteSpin::SetWidgetValue2(float, float)
    {"_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_", "_ZTV13CWidgetSlider", "swIIIII", 16, 632}, // CWidgetSlider::CWidgetSlider(char const*, WidgetPosition const&, unsigned int, unsigned int, unsigned int, CTouchInterface::WidgetIDs, CTouchInterface::WidgetIDs)
    {"_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_", "_ZTV13CWidgetSlider", "swIIIII", 16, 632}, // CWidgetSlider::CWidgetSlider(char const*, WidgetPosition const&, unsigned int, unsigned int, unsigned int, CTouchInterface::WidgetIDs, CTouchInterface::WidgetIDs)
    {"_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition", "_ZTV18CWidgetThumbCircle", "sw", 16, 264}, // CWidgetThumbCircle::CWidgetThumbCircle(char const*, WidgetPosition const&)
    {"_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition", "_ZTV18CWidgetThumbCircle", "sw", 16, 264}, // CWidgetThumbCircle::CWidgetThumbCircle(char const*, WidgetPosition const&)
    {"_ZN16CharSelectScreenC2EPKcb", "_ZTV16CharSelectScreen", "sB", 16, 96}, // CharSelectScreen::CharSelectScreen(char const*, bool)
    {"_ZN16CharSelectScreen11GetMenuLeftEv", "_ZTV16CharSelectScreen", "", 4, 96}, // CharSelectScreen::GetMenuLeft()
    {"_ZN14ControlsScreenC2Ev", "_ZTV14ControlsScreen", "", 16, 96}, // ControlsScreen::ControlsScreen()
    {"_ZN14ControlsScreen15DoAdjustableHUDEP12SelectScreeni", "_ZTV14ControlsScreen", "eI", 17, 0}, // ControlsScreen::DoAdjustableHUD(SelectScreen*, int)
    {"_ZN10FlowScreenC2Ebb", "_ZTV10FlowScreen", "BB", 16, 120}, // FlowScreen::FlowScreen(bool, bool)
    {"_ZN10FlowScreen17SetPreviousScreenEP10MenuScreen", "_ZTV10FlowScreen", "e", 16, 120}, // FlowScreen::SetPreviousScreen(MenuScreen*)
    {"_ZN10GameScreenC2Ev", "_ZTV10GameScreen", "", 16, 96}, // GameScreen::GameScreen()
    {"_ZN22KeyboardControlsScreen16DoOnFootMappingsEv", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::DoOnFootMappings()
    {"_ZN22KeyboardControlsScreen17DoVehicleMappingsEv", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::DoVehicleMappings()
    {"_ZN22KeyboardControlsScreen7GetEndYEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetEndY()
    {"_ZN22KeyboardControlsScreen17GetMappingFromTagEPKc", "_ZTV22KeyboardControlsScreen", "s", 0, 688}, // KeyboardControlsScreen::GetMappingFromTag(char const*)
    {"_ZN22KeyboardControlsScreen11GetMenuLeftEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetMenuLeft()
    {"_ZN22KeyboardControlsScreen14GetScissorRectEv", "_ZTV22KeyboardControlsScreen", "", 12, 688}, // KeyboardControlsScreen::GetScissorRect()
    {"_ZN22KeyboardControlsScreen10GetScrollYEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetScrollY()
    {"_ZN22KeyboardControlsScreen8GetYSizeEi", "_ZTV22KeyboardControlsScreen", "I", 4, 688}, // KeyboardControlsScreen::GetYSize(int)
    {"_ZN22KeyboardControlsScreen19IsConflictedControlEPKc", "_ZTV22KeyboardControlsScreen", "s", 0, 688}, // KeyboardControlsScreen::IsConflictedControl(char const*)
    {"_ZN22KeyboardControlsScreen11IsScrollingEv", "_ZTV22KeyboardControlsScreen", "", 0, 688}, // KeyboardControlsScreen::IsScrolling()
    {"_ZN22KeyboardControlsScreenC2Ev", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::KeyboardControlsScreen()
    {"_ZN22KeyboardControlsScreen14LoopSelectionsEv", "_ZTV22KeyboardControlsScreen", "", 0, 688}, // KeyboardControlsScreen::LoopSelections()
    {"_ZN22KeyboardControlsScreen15ManageScrollingEf", "_ZTV22KeyboardControlsScreen", "F", 16, 688}, // KeyboardControlsScreen::ManageScrolling(float)
    {"_ZN22KeyboardControlsScreen8RemapKeyE13OSKeyboardKey12MouseButtons", "_ZTV22KeyboardControlsScreen", "II", 16, 688}, // KeyboardControlsScreen::RemapKey(OSKeyboardKey, MouseButtons)
    {"_ZN22KeyboardControlsScreen12WhitelistAddE10HIDMappingS0_", "_ZTV22KeyboardControlsScreen", "II", 16, 688}, // KeyboardControlsScreen::WhitelistAdd(HIDMapping, HIDMapping)
    {"_ZN22KeyboardControlsScreenD2Ev", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::~KeyboardControlsScreen()
    {"_ZN14LanguageScreen7EnglishEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::English(SelectScreen*, int)
    {"_ZN14LanguageScreen6FrenchEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::French(SelectScreen*, int)
    {"_ZN14LanguageScreen6GermanEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::German(SelectScreen*, int)
    {"_ZN14LanguageScreen7ItalianEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Italian(SelectScreen*, int)
    {"_ZN14LanguageScreen8JapeneseEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Japenese(SelectScreen*, int)
    {"_ZN14LanguageScreenC2Ev", "_ZTV14LanguageScreen", "", 16, 96}, // LanguageScreen::LanguageScreen()
    {"_ZN14LanguageScreen7RussianEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Russian(SelectScreen*, int)
    {"_ZN14LanguageScreen7SpanishEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Spanish(SelectScreen*, int)
    {"_ZN14MainMenuScreen11AddAllItemsEv", "_ZTV14MainMenuScreen", "", 16, 120}, // MainMenuScreen::AddAllItems()
    {"_ZN10MenuScreenC2Eb", "_ZTV10MenuScreen", "B", 16, 24}, // MenuScreen::MenuScreen(bool)
    {"_ZN10MobileMenu17GetRandomBGCoordsEv", "_ZTV10MobileMenu", "", 8, 208}, // MobileMenu::GetRandomBGCoords()
    {"_ZN14MobileSettings14GetMaxResWidthEv", "_ZTV14MobileSettings", "", 1, 0}, // MobileSettings::GetMaxResWidth()
    {"_ZN8OkScreen6OkFuncEP12SelectScreeni", "_ZTV8OkScreen", "eI", 17, 0}, // OkScreen::OkFunc(SelectScreen*, int)
    {"_ZN16SaveSelectScreen13SaveSelection8GetColorEv", "_ZTVN16SaveSelectScreen13SaveSelectionE", "", 0, 24}, // SaveSelectScreen::SaveSelection::GetColor()
    {"_ZN16SaveSelectScreen13SaveSelection8GetTitleEv", "_ZTVN16SaveSelectScreen13SaveSelectionE", "", 0, 24}, // SaveSelectScreen::SaveSelection::GetTitle()
    {"_ZN14SettingsScreenC2Ev", "_ZTV14SettingsScreen", "", 16, 120}, // SettingsScreen::SettingsScreen()
    {"_ZN11StatsScreen12GetMenuRightEv", "_ZTV11StatsScreen", "", 4, 88}, // StatsScreen::GetMenuRight()
    {"_ZN11StatsScreen8StatsCatEP12SelectScreeni", "_ZTV11StatsScreen", "eI", 17, 0}, // StatsScreen::StatsCat(SelectScreen*, int)
    {"_ZN11StatsScreenC2Ev", "_ZTV11StatsScreen", "", 16, 88}, // StatsScreen::StatsScreen()
    {"_ZN9Telemetry13SendTelemetryEv", "_ZTV9Telemetry", "", 17, 0}, // Telemetry::SendTelemetry()
    {"_ZN11YesNoScreen6NoFuncEP12SelectScreeni", "_ZTV11YesNoScreen", "eI", 17, 0}, // YesNoScreen::NoFunc(SelectScreen*, int)
    {"_ZN11YesNoScreen7YesFuncEP12SelectScreeni", "_ZTV11YesNoScreen", "eI", 17, 0}, // YesNoScreen::YesFunc(SelectScreen*, int)
    {"_Z14ClearMenuStatsv", "", "", 17, 0}, // ClearMenuStats()
    {"_Z15Menu_ClearSlotsv", "", "", 17, 0}, // Menu_ClearSlots()
    {"_Z15Menu_DeleteSloti", "", "I", 1, 0}, // Menu_DeleteSlot(int)
    {"_Z14Menu_MapUpdatef", "", "F", 17, 0}, // Menu_MapUpdate(float)
    {"_Z14Menu_PauseGameb", "", "B", 17, 0}, // Menu_PauseGame(bool)
    {"_ZL11OnSelectKeyP12SelectScreeni", "", "eI", 17, 0}, // OnSelectKey(SelectScreen*, int)
    {"_Z18ProcessMapTeleportbf", "", "BF", 1, 0}, // ProcessMapTeleport(bool, float)
    {"_Z18ProcessShaderCachev", "", "", 17, 0}, // ProcessShaderCache()
    {"_Z21RestorePlayerControlsv", "", "", 17, 0}, // RestorePlayerControls()
    {"_Z26SettingsBeforeStartingGamev", "", "", 17, 0}, // SettingsBeforeStartingGame()
    {"_Z13UpdateMapAreab", "", "B", 17, 0}, // UpdateMapArea(bool)
    {"_Z15UpdateTelemetryv", "", "", 17, 0}, // UpdateTelemetry()
    {"_ZN11AudioScreen14RadioSelection11HandleInputEP12SelectScreenf", "_ZTVN11AudioScreen14RadioSelectionE", "eF", 16, 152}, // AudioScreen::RadioSelection::HandleInput(SelectScreen*, float)
    {"_ZN11AudioScreen6OnBackEv", "_ZTV11AudioScreen", "", 16, 96}, // AudioScreen::OnBack()
    {"_ZN11AudioScreen17OnRestoreDefaultsEP12SelectScreeni", "_ZTV11AudioScreen", "eI", 17, 0}, // AudioScreen::OnRestoreDefaults(SelectScreen*, int)
    {"_ZN11AudioScreen6UpdateEf", "_ZTV11AudioScreen", "F", 16, 96}, // AudioScreen::Update(float)
    {"_ZN11BriefScreen6UpdateEf", "_ZTV11BriefScreen", "F", 16, 112}, // BriefScreen::Update(float)
    {"_ZN14CAdjustableHUD13EnableButtonsEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::EnableButtons()
    {"_ZN14CAdjustableHUD22RestoreButtonPositionsEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::RestoreButtonPositions()
    {"_ZN14CAdjustableHUD15RestoreDefaultsEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::RestoreDefaults()
    {"_ZN14CAdjustableHUD6ToggleEv", "_ZTV14CAdjustableHUD", "", 17, 0}, // CAdjustableHUD::Toggle()
    {"_ZN14CAdjustableHUD6UpdateEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::Update()
    {"_ZN4CHID19CheckForInputChangeEv", "_ZTV4CHID", "", 17, 0}, // CHID::CheckForInputChange()
    {"_ZN4CHID15FlushQueuedTextEv", "_ZTV4CHID", "", 17, 0}, // CHID::FlushQueuedText()
    {"_ZN4CHID16RemoveQueuedTextEv", "_ZTV4CHID", "", 17, 0}, // CHID::RemoveQueuedText()
    {"_ZN4CHID6UpdateEv", "_ZTV4CHID", "", 17, 0}, // CHID::Update()
    {"_ZN12CHIDJoystick14InternalUpdateEv", "_ZTV12CHIDJoystick", "", 16, 40}, // CHIDJoystick::InternalUpdate()
    {"_ZN12CHIDKeyboard23InternalFlushQueuedTextEv", "_ZTV12CHIDKeyboard", "", 16, 2440}, // CHIDKeyboard::InternalFlushQueuedText()
    {"_ZN12CHIDKeyboard24InternalRemoveQueuedTextEv", "_ZTV12CHIDKeyboard", "", 16, 2440}, // CHIDKeyboard::InternalRemoveQueuedText()
    {"_ZN12CHIDKeyboard22RestoreDefaultMappingsEv", "_ZTV12CHIDKeyboard", "", 17, 0}, // CHIDKeyboard::RestoreDefaultMappings()
    {"_ZN4CHud8ShutdownEv", "_ZTV4CHud", "", 17, 0}, // CHud::Shutdown()
    {"_ZN14CLoadingScreen8ContinueEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::Continue()
    {"_ZN14CLoadingScreen5PauseEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::Pause()
    {"_ZN14CLoadingScreen8ShutdownEb", "_ZTV14CLoadingScreen", "B", 17, 0}, // CLoadingScreen::Shutdown(bool)
    {"_ZN14CLoadingScreen11StartFadingEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::StartFading()
    {"_ZN14CLoadingScreen6UpdateEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::Update()
    {"_ZN12CMenuManager21CheckCodesForControlsEi", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::CheckCodesForControls(int)
    {"_ZN12CMenuManager22CheckFrontEndDownInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndDownInput()
    {"_ZN12CMenuManager22CheckFrontEndLeftInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndLeftInput()
    {"_ZN12CMenuManager23CheckFrontEndRightInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndRightInput()
    {"_ZN12CMenuManager20CheckFrontEndUpInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndUpInput()
    {"_ZN12CMenuManager10CheckHoverEiiii", "_ZTV12CMenuManager", "IIII", 0, 7008}, // CMenuManager::CheckHover(int, int, int, int)
    {"_ZN12CMenuManager25CheckMissionPackValidMenuEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckMissionPackValidMenu()
    {"_ZN12CMenuManager25CheckRedefineControlInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckRedefineControlInput()
    {"_ZN12CMenuManager19CheckSliderMovementEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::CheckSliderMovement(signed char)
    {"_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DoSettingsBeforeStartingAGame()
    {"_ZN12CMenuManager7ProcessEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::Process()
    {"_ZN12CMenuManager18ProcessFileActionsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::ProcessFileActions()
    {"_ZN12CMenuManager18ProcessMenuOptionsEaPhh", "_ZTV12CMenuManager", "IaI", 16, 7008}, // CMenuManager::ProcessMenuOptions(signed char, unsigned char*, unsigned char)
    {"_ZN12CMenuManager25ProcessMissionPackNewGameEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::ProcessMissionPackNewGame()
    {"_ZN12CMenuManager20ProcessPCMenuOptionsEah", "_ZTV12CMenuManager", "II", 0, 7008}, // CMenuManager::ProcessPCMenuOptions(signed char, unsigned char)
    {"_ZN12CMenuManager16ProcessUserInputEhhhha", "_ZTV12CMenuManager", "IIIII", 16, 7008}, // CMenuManager::ProcessUserInput(unsigned char, unsigned char, unsigned char, unsigned char, signed char)
    {"_ZN12CMenuManager15ResetHelperTextEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::ResetHelperText()
    {"_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh", "_ZTV11CMenuSystem", "IIIIIIIIIIIII", 17, 0}, // CMenuSystem::ActivateItems(unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem15ActivateOneItemEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::ActivateOneItem(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem14CheckForAcceptEh", "_ZTV11CMenuSystem", "I", 1, 0}, // CMenuSystem::CheckForAccept(unsigned char)
    {"_ZN11CMenuSystem16CheckForSelectedEh", "_ZTV11CMenuSystem", "I", 1, 0}, // CMenuSystem::CheckForSelected(unsigned char)
    {"_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh", "_ZTV11CMenuSystem", "IsFFFIIII", 1, 0}, // CMenuSystem::CreateNewMenu(unsigned char, char*, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_", "_ZTV11CMenuSystem", "IIsssssssssssss", 17, 0}, // CMenuSystem::InsertMenu(unsigned char, unsigned char, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*)
    {"_ZN11CMenuSystem17InsertOneMenuItemEhhhPc", "_ZTV11CMenuSystem", "IIIs", 17, 0}, // CMenuSystem::InsertOneMenuItem(unsigned char, unsigned char, unsigned char, char*)
    {"_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii", "_ZTV11CMenuSystem", "IIIsII", 17, 0}, // CMenuSystem::InsertOneMenuItemWithNumber(unsigned char, unsigned char, unsigned char, char*, int, int)
    {"_ZN11CMenuSystem7ProcessEa", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::Process(signed char)
    {"_ZN15CTouchInterface9CreateAllEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::CreateAll()
    {"_ZN15CTouchInterface6UpdateEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::Update()
    {"_ZN19CWidgetButtonAttack6UpdateEv", "_ZTV19CWidgetButtonAttack", "", 16, 200}, // CWidgetButtonAttack::Update()
    {"_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj", "_ZTV15CWidgetHelpText", "gBIFFI", 16, 8408}, // CWidgetHelpText::AddMessageToQueue(unsigned short*, bool, unsigned short, float, float, unsigned int)
    {"_ZN15CWidgetHelpText10ClearQueueEb", "_ZTV15CWidgetHelpText", "B", 16, 8408}, // CWidgetHelpText::ClearQueue(bool)
    {"_ZN15CWidgetHelpText20GetNumQueuedMessagesEv", "_ZTV15CWidgetHelpText", "", 0, 8408}, // CWidgetHelpText::GetNumQueuedMessages()
    {"_ZN15CWidgetHelpText14IsStringQueuedEPt", "_ZTV15CWidgetHelpText", "g", 0, 8408}, // CWidgetHelpText::IsStringQueued(unsigned short*)
    {"_ZN15CWidgetHelpText7ProcessEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::Process()
    {"_ZN15CWidgetHelpText21ProcessMidScreenStyleEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::ProcessMidScreenStyle()
    {"_ZN15CWidgetHelpText15ProcessTopStyleEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::ProcessTopStyle()
    {"_ZN15CWidgetHelpText6UpdateEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::Update()
    {"_ZN11CWidgetList6UpdateEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::Update()
    {"_ZN15CWidgetListShop6UpdateEv", "_ZTV15CWidgetListShop", "", 16, 74256}, // CWidgetListShop::Update()
    {"_ZN17CWidgetPlayerInfo6UpdateEv", "_ZTV17CWidgetPlayerInfo", "", 16, 216}, // CWidgetPlayerInfo::Update()
    {"_ZN25CWidgetRegionRhythmSelect6UpdateEv", "_ZTV25CWidgetRegionRhythmSelect", "", 16, 272}, // CWidgetRegionRhythmSelect::Update()
    {"_ZN19CWidgetRegionSprint6UpdateEv", "_ZTV19CWidgetRegionSprint", "", 16, 192}, // CWidgetRegionSprint::Update()
    {"_ZN13CWidgetReplay18ForceStopRecordingEv", "_ZTV13CWidgetReplay", "", 16, 192}, // CWidgetReplay::ForceStopRecording()
    {"_ZN13CWidgetReplay6UpdateEv", "_ZTV13CWidgetReplay", "", 16, 192}, // CWidgetReplay::Update()
    {"_ZN19CWidgetRouletteSpin6UpdateEv", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::Update()
    {"_ZN16CharSelectScreen6UpdateEf", "_ZTV16CharSelectScreen", "F", 16, 96}, // CharSelectScreen::Update(float)
    {"_ZN18ConfirmationScreen9GetStartYEv", "_ZTV18ConfirmationScreen", "", 4, 104}, // ConfirmationScreen::GetStartY()
    {"_ZN14ControlsScreen18OnKeyboardControlsEP12SelectScreeni", "_ZTV14ControlsScreen", "eI", 17, 0}, // ControlsScreen::OnKeyboardControls(SelectScreen*, int)
    {"_ZN12DeleteScreen21DeleteScreenSelection13ConfirmDeleteEPv", "_ZTVN12DeleteScreen21DeleteScreenSelectionE", "a", 17, 0}, // DeleteScreen::DeleteScreenSelection::ConfirmDelete(void*)
    {"_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf", "_ZTVN12DeleteScreen21DeleteScreenSelectionE", "eF", 16, 24}, // DeleteScreen::DeleteScreenSelection::HandleInput(SelectScreen*, float)
    {"_ZN14DownloadScreen6OnBackEv", "_ZTV14DownloadScreen", "", 16, 104}, // DownloadScreen::OnBack()
    {"_ZN10FlowScreen8OnBriefsEv", "_ZTV10FlowScreen", "", 16, 120}, // FlowScreen::OnBriefs()
    {"_ZN10FlowScreen7OnStatsEv", "_ZTV10FlowScreen", "", 16, 120}, // FlowScreen::OnStats()
    {"_ZN10FlowScreen6UpdateEf", "_ZTV10FlowScreen", "F", 16, 120}, // FlowScreen::Update(float)
    {"_ZN22KeyboardControlsScreen9GetStartYEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetStartY()
    {"_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf", "_ZTVN22KeyboardControlsScreen24KeyboardMappingSelectionE", "eF", 16, 32}, // KeyboardControlsScreen::KeyboardMappingSelection::HandleInput(SelectScreen*, float)
    {"_ZN22KeyboardControlsScreen6OnBackEv", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::OnBack()
    {"_ZN22KeyboardControlsScreen6UpdateEf", "_ZTV22KeyboardControlsScreen", "F", 16, 688}, // KeyboardControlsScreen::Update(float)
    {"_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf", "_ZTVN10LoadScreen19LoadScreenSelectionE", "eF", 16, 24}, // LoadScreen::LoadScreenSelection::HandleInput(SelectScreen*, float)
    {"_ZN14MainMenuScreen6OnBackEv", "_ZTV14MainMenuScreen", "", 16, 120}, // MainMenuScreen::OnBack()
    {"_ZN14MainMenuScreen8OnResumeEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnResume()
    {"_ZN14MainMenuScreen10OnSettingsEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnSettings()
    {"_ZN14MainMenuScreen11OnStartGameEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnStartGame()
    {"_ZN14MainMenuScreen6UpdateEf", "_ZTV14MainMenuScreen", "F", 16, 120}, // MainMenuScreen::Update(float)
    {"_ZN10MobileMenu13PopAllScreensEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::PopAllScreens()
    {"_ZN10MobileMenu14ProcessPendingEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::ProcessPending()
    {"_ZN10MobileMenu6UpdateEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Update()
    {"_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf", "_ZTVN10SaveScreen19SaveScreenSelectionE", "eF", 16, 32}, // SaveScreen::SaveScreenSelection::HandleInput(SelectScreen*, float)
    {"_ZN12SelectScreen15ActionSelection11HandleInputEPS_f", "_ZTVN12SelectScreen15ActionSelectionE", "eF", 16, 32}, // SelectScreen::ActionSelection::HandleInput(SelectScreen*, float)
    {"_ZN12SelectScreen16SettingSelection11HandleInputEPS_f", "_ZTVN12SelectScreen16SettingSelectionE", "eF", 16, 40}, // SelectScreen::SettingSelection::HandleInput(SelectScreen*, float)
    {"_ZN12SelectScreen12OnSocialClubEPS_i", "_ZTV12SelectScreen", "eI", 17, 0}, // SelectScreen::OnSocialClub(SelectScreen*, int)
    {"_ZN12SelectScreen6UpdateEf", "_ZTV12SelectScreen", "F", 16, 72}, // SelectScreen::Update(float)
    {"_ZN14SettingsScreen16OnAdjustControlsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnAdjustControls()
    {"_ZN14SettingsScreen6OnBackEv", "_ZTV14SettingsScreen", "", 16, 120}, // SettingsScreen::OnBack()
    {"_ZN14SettingsScreen13OnGameOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnGameOptions()
    {"_ZN14SettingsScreen17OnLanguageOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnLanguageOptions()
    {"_ZN14SettingsScreen14OnSoundOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnSoundOptions()
    {"_ZN15StartGameScreen12OnDeleteGameEv", "_ZTV15StartGameScreen", "", 17, 0}, // StartGameScreen::OnDeleteGame()
    {"_ZN15StartGameScreen14OnNewGameCheckEv", "_ZTV15StartGameScreen", "", 17, 0}, // StartGameScreen::OnNewGameCheck()
    {"_ZN11StatsScreen6UpdateEf", "_ZTV11StatsScreen", "F", 16, 88}, // StatsScreen::Update(float)
    {"_Z15AddSCCloudWatchv", "", "", 17, 0}, // AddSCCloudWatch()
    {"_Z14AllowNagScreenv", "", "", 1, 0}, // AllowNagScreen()
    {"_Z14DestroyTextureRP9RwTexture", "", "T", 17, 0}, // DestroyTexture(RwTexture*&)
    {"_Z14DownloadThreadPv", "", "a", 1, 0}, // DownloadThread(void*)
    {"_Z19GetDownloadFilenamei", "", "I", 1, 0}, // GetDownloadFilename(int)
    {"_Z10GetTexturePKc", "", "s", 1, 0}, // GetTexture(char const*)
    {"_Z15InitProfileDatav", "", "", 17, 0}, // InitProfileData()
    {"_Z11IsCloudSloti", "", "I", 1, 0}, // IsCloudSlot(int)
    {"_Z16IsFileDownloadedi", "", "I", 1, 0}, // IsFileDownloaded(int)
    {"_Z18IsSCCloudAvailablev", "", "", 1, 0}, // IsSCCloudAvailable()
    {"_Z13IsSCCloudFreev", "", "", 1, 0}, // IsSCCloudFree()
    {"_Z13LoadMenuStatsPv", "", "a", 17, 0}, // LoadMenuStats(void*)
    {"_Z14LoadMenuValuesPv", "", "a", 17, 0}, // LoadMenuValues(void*)
    {"_Z13LoadOtherDataPv", "", "a", 17, 0}, // LoadOtherData(void*)
    {"_Z13LoadTelemetryv", "", "", 17, 0}, // LoadTelemetry()
    {"_Z9LoadUsagePv", "", "a", 17, 0}, // LoadUsage(void*)
    {"_Z19Menu_DrawLoadScreenbi", "", "BI", 17, 0}, // Menu_DrawLoadScreen(bool, int)
    {"_Z17Menu_LoadFailedOKPv", "", "a", 17, 0}, // Menu_LoadFailedOK(void*)
    {"_Z17Menu_LoadSettingsv", "", "", 17, 0}, // Menu_LoadSettings()
    {"_Z13Menu_LoadSloti", "", "I", 1, 0}, // Menu_LoadSlot(int)
    {"_Z17Menu_MapInitPausev", "", "", 17, 0}, // Menu_MapInitPause()
    {"_Z14Menu_MapRenderv", "", "", 17, 0}, // Menu_MapRender()
    {"_Z18Menu_PopulateSavesb", "", "B", 17, 0}, // Menu_PopulateSaves(bool)
    {"_Z17Menu_SaveFailedOKPv", "", "a", 17, 0}, // Menu_SaveFailedOK(void*)
    {"_Z17Menu_SaveSettingsv", "", "", 17, 0}, // Menu_SaveSettings()
    {"_Z19NeedsAmazonDownloadv", "", "", 1, 0}, // NeedsAmazonDownload()
    {"_Z23NewSCCloudSaveAvailablei", "", "I", 1, 0}, // NewSCCloudSaveAvailable(int)
    {"_Z13PlayBackSoundv", "", "", 17, 0}, // PlayBackSound()
    {"_Z14PlayErrorSoundv", "", "", 17, 0}, // PlayErrorSound()
    {"_Z12PlayNavSoundv", "", "", 17, 0}, // PlayNavSound()
    {"_Z15PlaySelectSoundv", "", "", 17, 0}, // PlaySelectSound()
    {"_Z19ProcessDataDownloadv", "", "", 1, 0}, // ProcessDataDownload()
    {"_Z22SCCloudSaveStateUpdatev", "", "", 17, 0}, // SCCloudSaveStateUpdate()
    {"_Z17SaveGameToSCCloudiPKci", "", "IsI", 17, 0}, // SaveGameToSCCloud(int, char const*, int)
    {"_Z13SaveMenuStatsPv", "", "a", 17, 0}, // SaveMenuStats(void*)
    {"_Z21SaveSCCloudGameToDiskiPvi", "", "IaI", 17, 0}, // SaveSCCloudGameToDisk(int, void*, int)
    {"_Z13SaveTelemetryv", "", "", 17, 0}, // SaveTelemetry()
    {"_Z9SaveUsagePv", "", "a", 17, 0}, // SaveUsage(void*)
    {"_Z17SetupDataDownloadv", "", "", 17, 0}, // SetupDataDownload()
    {"_Z13StartDownloadi", "", "I", 17, 0}, // StartDownload(int)
    {"_Z16UpdateCloudSavesv", "", "", 17, 0}, // UpdateCloudSaves()
    {"_Z14WriteCloudInfov", "", "", 17, 0}, // WriteCloudInfo()
    {"_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f", "_ZTVN11AudioScreen14RadioSelectionE", "eWWF", 16, 152}, // AudioScreen::RadioSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN11AudioScreen6RenderEi", "_ZTV11AudioScreen", "I", 16, 96}, // AudioScreen::Render(int)
    {"_ZN11BriefScreen8DrawBackEb", "_ZTV11BriefScreen", "B", 16, 112}, // BriefScreen::DrawBack(bool)
    {"_ZN11BriefScreen6RenderEi", "_ZTV11BriefScreen", "I", 16, 112}, // BriefScreen::Render(int)
    {"_ZN14CAdjustableHUD4DrawEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::Draw()
    {"_ZN14CAdjustableHUD10SaveToDiskEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::SaveToDisk()
    {"_ZN14CAdjustableHUD11SetTexturesEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::SetTextures()
    {"_ZN4CHID12DrawHelpIconEPKc10HIDMappingfffib", "_ZTV4CHID", "sIFFFIB", 17, 0}, // CHID::DrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDJoystick20InternalDrawHelpIconEPKc10HIDMappingfffib", "_ZTV12CHIDJoystick", "sIFFFIB", 16, 40}, // CHIDJoystick::InternalDrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDKeyboard20InternalDrawHelpIconEPKc10HIDMappingfffib", "_ZTV12CHIDKeyboard", "sIFFFIB", 16, 2440}, // CHIDKeyboard::InternalDrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDKeyboard20LoadMappingsFromDiskEb", "_ZTV12CHIDKeyboard", "B", 0, 2440}, // CHIDKeyboard::LoadMappingsFromDisk(bool)
    {"_ZN12CHIDKeyboard15QueueTextRenderE10HIDMappingfffib", "_ZTV12CHIDKeyboard", "IFFFIB", 16, 2440}, // CHIDKeyboard::QueueTextRender(HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDKeyboard18SaveMappingsToDiskEv", "_ZTV12CHIDKeyboard", "", 16, 2440}, // CHIDKeyboard::SaveMappingsToDisk()
    {"_ZN4CHud4DrawEv", "_ZTV4CHud", "", 17, 0}, // CHud::Draw()
    {"_ZN4CHud13DrawAfterFadeEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawAfterFade()
    {"_ZN4CHud12DrawAreaNameEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawAreaName()
    {"_ZN4CHud23DrawBustedWastedMessageEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawBustedWastedMessage()
    {"_ZN4CHud14DrawCrossHairsEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawCrossHairs()
    {"_ZN4CHud12DrawHelpTextEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawHelpText()
    {"_ZN4CHud17DrawMissionTimersEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawMissionTimers()
    {"_ZN4CHud16DrawMissionTitleEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawMissionTitle()
    {"_ZN4CHud17DrawOddJobMessageEh", "_ZTV4CHud", "I", 17, 0}, // CHud::DrawOddJobMessage(unsigned char)
    {"_ZN4CHud9DrawRadarEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawRadar()
    {"_ZN4CHud14DrawScriptTextEh", "_ZTV4CHud", "I", 17, 0}, // CHud::DrawScriptText(unsigned char)
    {"_ZN4CHud13DrawSubtitlesEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawSubtitles()
    {"_ZN4CHud24DrawSuccessFailedMessageEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawSuccessFailedMessage()
    {"_ZN4CHud15DrawVehicleNameEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawVehicleName()
    {"_ZN4CHud14DrawVitalStatsEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawVitalStats()
    {"_ZN14CLoadingScreen14DisplayMessageEPKc", "_ZTV14CLoadingScreen", "s", 17, 0}, // CLoadingScreen::DisplayMessage(char const*)
    {"_ZN14CLoadingScreen17DisplayNextSplashEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DisplayNextSplash()
    {"_ZN14CLoadingScreen15DisplayPCScreenEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DisplayPCScreen()
    {"_ZN14CLoadingScreen15DoPCTitleFadeInEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DoPCTitleFadeIn()
    {"_ZN14CLoadingScreen16DoPCTitleFadeOutEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DoPCTitleFadeOut()
    {"_ZN14CLoadingScreen4InitEbb", "_ZTV14CLoadingScreen", "BB", 17, 0}, // CLoadingScreen::Init(bool, bool)
    {"_ZN14CLoadingScreen12LoadSplashesEhh", "_ZTV14CLoadingScreen", "II", 17, 0}, // CLoadingScreen::LoadSplashes(unsigned char, unsigned char)
    {"_ZN14CLoadingScreen14NewChunkLoadedEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::NewChunkLoaded()
    {"_ZN14CLoadingScreen16RenderLoadingBarEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::RenderLoadingBar()
    {"_ZN14CLoadingScreen12RenderSplashEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::RenderSplash()
    {"_ZN14CLoadingScreen15SetChunksToLoadEib", "_ZTV14CLoadingScreen", "IB", 17, 0}, // CLoadingScreen::SetChunksToLoad(int, bool)
    {"_ZN14CLoadingScreen16SetLoadingBarMsgEPKcS1_", "_ZTV14CLoadingScreen", "ss", 17, 0}, // CLoadingScreen::SetLoadingBarMsg(char const*, char const*)
    {"_ZN12CMenuManager17DisplayHelperTextEPc", "_ZTV12CMenuManager", "s", 16, 7008}, // CMenuManager::DisplayHelperText(char*)
    {"_ZN12CMenuManager13DisplaySliderEffffffi", "_ZTV12CMenuManager", "FFFFFFI", 0, 7008}, // CMenuManager::DisplaySlider(float, float, float, float, float, float, int)
    {"_ZN12CMenuManager14DrawBackgroundEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawBackground()
    {"_ZN12CMenuManager28DrawContollerScreenExtraTextEi", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::DrawContollerScreenExtraText(int)
    {"_ZN12CMenuManager19DrawControllerBoundEtb", "_ZTV12CMenuManager", "IB", 16, 7008}, // CMenuManager::DrawControllerBound(unsigned short, bool)
    {"_ZN12CMenuManager25DrawControllerSetupScreenEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawControllerSetupScreen()
    {"_ZN12CMenuManager12DrawFrontEndEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawFrontEnd()
    {"_ZN12CMenuManager18DrawQuitGameScreenEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawQuitGameScreen()
    {"_ZN12CMenuManager17DrawStandardMenusEh", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::DrawStandardMenus(unsigned char)
    {"_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh", "_ZTV12CMenuManager", "qsIRII", 16, 7008}, // CMenuManager::DrawWindow(CRect const&, char*, unsigned char, CRGBA, unsigned char, unsigned char)
    {"_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h", "_ZTV12CMenuManager", "FFFssI", 16, 7008}, // CMenuManager::DrawWindowedText(float, float, float, char*, char*, unsigned char)
    {"_ZN12CMenuManager10InitialiseEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::Initialise()
    {"_ZN12CMenuManager33InitialiseChangedLanguageSettingsEb", "_ZTV12CMenuManager", "B", 16, 7008}, // CMenuManager::InitialiseChangedLanguageSettings(bool)
    {"_ZN12CMenuManager15LoadAllTexturesEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::LoadAllTextures()
    {"_ZN12CMenuManager12LoadSettingsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::LoadSettings()
    {"_ZN12CMenuManager8PrintMapEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintMap()
    {"_ZN12CMenuManager16ProcessStreamingEh", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::ProcessStreaming(unsigned char)
    {"_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SaveLoadFileError_SetUpErrorScreen()
    {"_ZN12CMenuManager12SaveSettingsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SaveSettings()
    {"_ZN12CMenuManager15SaveStatsToFileEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SaveStatsToFile()
    {"_ZN12CMenuManager23SetFrontEndRenderStatesEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SetFrontEndRenderStates()
    {"_ZN12CMenuManager14UnloadTexturesEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::UnloadTextures()
    {"_ZN11CMenuSystem7DisplayEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::Display(unsigned char, unsigned char)
    {"_ZN11CMenuSystem15DisplayGridMenuEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::DisplayGridMenu(unsigned char, unsigned char)
    {"_ZN11CMenuSystem19DisplayStandardMenuEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::DisplayStandardMenu(unsigned char, unsigned char)
    {"_ZN11CMenuSystem10InitialiseEv", "_ZTV11CMenuSystem", "", 17, 0}, // CMenuSystem::Initialise()
    {"_ZN6CRadar13Draw3dMarkersEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::Draw3dMarkers()
    {"_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb", "_ZTV6CRadar", "qrB", 17, 0}, // CRadar::DrawAreaOnRadar(CRect const&, CRGBA const&, bool)
    {"_ZN6CRadar9DrawBlipsEf", "_ZTV6CRadar", "F", 17, 0}, // CRadar::DrawBlips(float)
    {"_ZN6CRadar13DrawCoordBlipEihif", "_ZTV6CRadar", "IIIF", 17, 0}, // CRadar::DrawCoordBlip(int, unsigned char, int, float)
    {"_ZN6CRadar14DrawEntityBlipEihif", "_ZTV6CRadar", "IIIF", 17, 0}, // CRadar::DrawEntityBlip(int, unsigned char, int, float)
    {"_ZN6CRadar10DrawLegendEiii", "_ZTV6CRadar", "III", 17, 0}, // CRadar::DrawLegend(int, int, int)
    {"_ZN6CRadar7DrawMapEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::DrawMap()
    {"_ZN6CRadar20DrawRadarGangOverlayEb", "_ZTV6CRadar", "B", 17, 0}, // CRadar::DrawRadarGangOverlay(bool)
    {"_ZN6CRadar12DrawRadarMapEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::DrawRadarMap()
    {"_ZN6CRadar13DrawRadarMaskEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::DrawRadarMask()
    {"_ZN6CRadar16DrawRadarSectionEiii", "_ZTV6CRadar", "III", 17, 0}, // CRadar::DrawRadarSection(int, int, int)
    {"_ZN6CRadar19DrawRadarSectionMapEii5CRectf", "_ZTV6CRadar", "IIQF", 17, 0}, // CRadar::DrawRadarSectionMap(int, int, CRect, float)
    {"_ZN6CRadar15DrawRadarSpriteEtffh", "_ZTV6CRadar", "IFFI", 17, 0}, // CRadar::DrawRadarSprite(unsigned short, float, float, unsigned char)
    {"_ZN6CRadar23DrawRotatingRadarSpriteEP9CSprite2dffff5CRGBA", "_ZTV6CRadar", "dFFFFR", 17, 0}, // CRadar::DrawRotatingRadarSprite(CSprite2d*, float, float, float, float, CRGBA)
    {"_ZN6CRadar20DrawYouAreHereSpriteEff", "_ZTV6CRadar", "FF", 17, 0}, // CRadar::DrawYouAreHereSprite(float, float)
    {"_ZN6CRadar15InitFrontEndMapEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::InitFrontEndMap()
    {"_ZN6CRadar12LoadTexturesEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::LoadTextures()
    {"_ZN6CRadar15ShowRadarMarkerE7CVectorjf", "_ZTV6CRadar", "VIF", 17, 0}, // CRadar::ShowRadarMarker(CVector, unsigned int, float)
    {"_ZN6CRadar14ShowRadarTraceEffjhhhh", "_ZTV6CRadar", "FFIIIII", 17, 0}, // CRadar::ShowRadarTrace(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh", "_ZTV6CRadar", "FFIIIIII", 17, 0}, // CRadar::ShowRadarTraceWithHeight(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN6CRadar19StreamRadarSectionsEii", "_ZTV6CRadar", "II", 17, 0}, // CRadar::StreamRadarSections(int, int)
    {"_ZN5CText4LoadEh", "_ZTV5CText", "I", 16, 2736}, // CText::Load(unsigned char)
    {"_ZN5CText19LoadMissionPackTextEv", "_ZTV5CText", "", 16, 2736}, // CText::LoadMissionPackText()
    {"_ZN5CText15LoadMissionTextEPc", "_ZTV5CText", "s", 16, 2736}, // CText::LoadMissionText(char*)
    {"_ZN5CText15ReadChunkHeaderEP11ChunkHeaderyPjh", "_ZTV5CText", "aIyI", 0, 2736}, // CText::ReadChunkHeader(ChunkHeader*, unsigned long long, unsigned int*, unsigned char)
    {"_ZN5CText6UnloadEh", "_ZTV5CText", "I", 16, 2736}, // CText::Unload(unsigned char)
    {"_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb", "_ZTV15CTouchInterface", "SIIwBBB", 17, 0}, // CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, WidgetPosition&, bool, bool, bool)
    {"_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb", "_ZTV15CTouchInterface", "SIIBBB", 17, 0}, // CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, bool, bool, bool)
    {"_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb", "_ZTV15CTouchInterface", "sSIwB", 17, 0}, // CTouchInterface::CreateShopWidget(char const*, char const**, int, WidgetPosition&, bool)
    {"_ZN15CTouchInterface20CreateTapMeterWidgetEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::CreateTapMeterWidget()
    {"_ZN15CTouchInterface23CreateThumbCircleWidgetEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::CreateThumbCircleWidget()
    {"_ZN15CTouchInterface7DrawAllEb", "_ZTV15CTouchInterface", "B", 17, 0}, // CTouchInterface::DrawAll(bool)
    {"_ZN15CTouchInterface17LoadAllTextureDBsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::LoadAllTextureDBs()
    {"_ZN15CTouchInterface21LoadDefaultConfigFileEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::LoadDefaultConfigFile()
    {"_ZN15CTouchInterface12LoadFromFileEPKcb", "_ZTV15CTouchInterface", "sB", 17, 0}, // CTouchInterface::LoadFromFile(char const*, bool)
    {"_ZN15CTouchInterface13LoadTextureDBEv", "_ZTV15CTouchInterface", "", 1, 0}, // CTouchInterface::LoadTextureDB()
    {"_ZN15CTouchInterface17LoadTouchControlsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::LoadTouchControls()
    {"_ZN15CTouchInterface19UnloadAllTextureDBsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::UnloadAllTextureDBs()
    {"_ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime", "_ZTV15CTouchInterface", "a", 17, 0}, // CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*)
    {"_ZN7CWidget10SetScissorER5CRect", "_ZTV7CWidget", "q", 17, 0}, // CWidget::SetScissor(CRect&)
    {"_ZN7CWidget16SetTextureStaticER9CSprite2dPc", "_ZTV7CWidget", "ds", 17, 0}, // CWidget::SetTextureStatic(CSprite2d&, char*)
    {"_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi", "_ZTV13CWidgetButton", "IsFFFI", 17, 0}, // CWidgetButton::DrawHelpIconExplicit(HIDMapping, char const*, float, float, float, int)
    {"_ZN15CWidgetHelpText10RenderStatEffbf", "_ZTV15CWidgetHelpText", "FFBF", 16, 8408}, // CWidgetHelpText::RenderStat(float, float, bool, float)
    {"_ZN15CWidgetHelpText14RenderTopStyleEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::RenderTopStyle()
    {"_ZN16CWidgetInfoFrame13RenderRowTextE5CRectPKcf", "_ZTV16CWidgetInfoFrame", "QsF", 16, 208}, // CWidgetInfoFrame::RenderRowText(CRect, char const*, float)
    {"_ZN11CWidgetList4DrawEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::Draw()
    {"_ZN11CWidgetList14OnInitialTouchEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::OnInitialTouch()
    {"_ZN15CWidgetListShop4DrawEv", "_ZTV15CWidgetListShop", "", 16, 74256}, // CWidgetListShop::Draw()
    {"_ZN15CWidgetListShop12LoadFromFileEv", "_ZTV15CWidgetListShop", "", 17, 0}, // CWidgetListShop::LoadFromFile()
    {"_ZN15CWidgetListText4DrawEv", "_ZTV15CWidgetListText", "", 16, 73992}, // CWidgetListText::Draw()
    {"_ZN17CWidgetPlayerInfo4DrawEv", "_ZTV17CWidgetPlayerInfo", "", 16, 216}, // CWidgetPlayerInfo::Draw()
    {"_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf", "_ZTV17CWidgetPlayerInfo", "pQF", 16, 216}, // CWidgetPlayerInfo::DrawAmmo(CPed*, CRect, float)
    {"_ZN17CWidgetPlayerInfo12DrawHelpIconEPKcfffi", "_ZTV17CWidgetPlayerInfo", "sFFFI", 16, 216}, // CWidgetPlayerInfo::DrawHelpIcon(char const*, float, float, float, int)
    {"_ZN17CWidgetPlayerInfo10DrawWantedEv", "_ZTV17CWidgetPlayerInfo", "", 16, 216}, // CWidgetPlayerInfo::DrawWanted()
    {"_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf", "_ZTV17CWidgetPlayerInfo", "pQF", 16, 216}, // CWidgetPlayerInfo::DrawWeaponIcon(CPed*, CRect, float)
    {"_ZN17CWidgetPlayerInfo14RenderArmorBarEif", "_ZTV17CWidgetPlayerInfo", "IF", 16, 216}, // CWidgetPlayerInfo::RenderArmorBar(int, float)
    {"_ZN17CWidgetPlayerInfo15RenderBreathBarEif", "_ZTV17CWidgetPlayerInfo", "IF", 16, 216}, // CWidgetPlayerInfo::RenderBreathBar(int, float)
    {"_ZN17CWidgetPlayerInfo15RenderHealthBarEif", "_ZTV17CWidgetPlayerInfo", "IF", 16, 216}, // CWidgetPlayerInfo::RenderHealthBar(int, float)
    {"_ZN18CWidgetRaceResults15RenderTitleTextE5CRectf", "_ZTV18CWidgetRaceResults", "QF", 16, 1632}, // CWidgetRaceResults::RenderTitleText(CRect, float)
    {"_ZN13CWidgetRacing13RenderRowTextEPKc5CRectS1_f", "_ZTV13CWidgetRacing", "sQsF", 16, 184}, // CWidgetRacing::RenderRowText(char const*, CRect, char const*, float)
    {"_ZN13CWidgetRegion9DrawFrameEf5CRectf", "_ZTV13CWidgetRegion", "FQF", 16, 168}, // CWidgetRegion::DrawFrame(float, CRect, float)
    {"_ZN25CWidgetRegionRhythmSelect4DrawEv", "_ZTV25CWidgetRegionRhythmSelect", "", 16, 272}, // CWidgetRegionRhythmSelect::Draw()
    {"_ZN30CWidgetRegionSteeringSelection11DrawButtonsEv", "_ZTV30CWidgetRegionSteeringSelection", "", 16, 304}, // CWidgetRegionSteeringSelection::DrawButtons()
    {"_ZN33CWidgetRegionTouchLayoutSelection18DrawAdaptedButtonsEv", "_ZTV33CWidgetRegionTouchLayoutSelection", "", 16, 280}, // CWidgetRegionTouchLayoutSelection::DrawAdaptedButtons()
    {"_ZN33CWidgetRegionTouchLayoutSelection18DrawClassicButtonsEv", "_ZTV33CWidgetRegionTouchLayoutSelection", "", 16, 280}, // CWidgetRegionTouchLayoutSelection::DrawClassicButtons()
    {"_ZN19CWidgetRouletteSpin4DrawEv", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::Draw()
    {"_ZN12CWidgetWager13RenderRowTextEPtS0_5CRectif", "_ZTV12CWidgetWager", "ggQIF", 16, 1368}, // CWidgetWager::RenderRowText(unsigned short*, unsigned short*, CRect, int, float)
    {"_ZN12CWidgetWager15RenderTitleTextE5CRectf", "_ZTV12CWidgetWager", "QF", 16, 1368}, // CWidgetWager::RenderTitleText(CRect, float)
    {"_ZN16CharSelectScreen6RenderEi", "_ZTV16CharSelectScreen", "I", 16, 96}, // CharSelectScreen::Render(int)
    {"_ZN15CloudWaitScreen6RenderEi", "_ZTV15CloudWaitScreen", "I", 16, 128}, // CloudWaitScreen::Render(int)
    {"_ZN18ConfirmationScreen6RenderEi", "_ZTV18ConfirmationScreen", "I", 16, 104}, // ConfirmationScreen::Render(int)
    {"_ZN13DisplayScreenC2Ev", "_ZTV13DisplayScreen", "", 16, 96}, // DisplayScreen::DisplayScreen()
    {"_ZN14DownloadScreen14CancelDownloadEPv", "_ZTV14DownloadScreen", "a", 17, 0}, // DownloadScreen::CancelDownload(void*)
    {"_ZN14DownloadScreenC2Ev", "_ZTV14DownloadScreen", "", 16, 104}, // DownloadScreen::DownloadScreen()
    {"_ZN14DownloadScreen6RenderEi", "_ZTV14DownloadScreen", "I", 16, 104}, // DownloadScreen::Render(int)
    {"_ZN14DownloadScreen13RetryDownloadEPv", "_ZTV14DownloadScreen", "a", 17, 0}, // DownloadScreen::RetryDownload(void*)
    {"_ZN10FlowScreen17DrawFeatheredQuadEP9CVector2DP5CRGBA", "_ZTV10FlowScreen", "xr", 16, 120}, // FlowScreen::DrawFeatheredQuad(CVector2D*, CRGBA*)
    {"_ZN10FlowScreen6RenderEi", "_ZTV10FlowScreen", "I", 16, 120}, // FlowScreen::Render(int)
    {"_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f", "_ZTVN22KeyboardControlsScreen24KeyboardMappingSelectionE", "eWWF", 16, 32}, // KeyboardControlsScreen::KeyboardMappingSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN22KeyboardControlsScreen6RenderEi", "_ZTV22KeyboardControlsScreen", "I", 16, 688}, // KeyboardControlsScreen::Render(int)
    {"_ZN10LoadScreen19LoadScreenSelection11ConfirmLoadEPv", "_ZTVN10LoadScreen19LoadScreenSelectionE", "a", 17, 0}, // LoadScreen::LoadScreenSelection::ConfirmLoad(void*)
    {"_ZN10LoadScreen19LoadScreenSelection4LoadEv", "_ZTVN10LoadScreen19LoadScreenSelectionE", "", 16, 24}, // LoadScreen::LoadScreenSelection::Load()
    {"_ZN10LoadScreen19LoadScreenSelection10LoadFailedEPv", "_ZTVN10LoadScreen19LoadScreenSelectionE", "a", 17, 0}, // LoadScreen::LoadScreenSelection::LoadFailed(void*)
    {"_ZN10LoadScreenC2Eb", "_ZTV10LoadScreen", "B", 16, 96}, // LoadScreen::LoadScreen(bool)
    {"_ZN14MainMenuScreen9HasCPSaveEv", "_ZTV14MainMenuScreen", "", 0, 120}, // MainMenuScreen::HasCPSave()
    {"_ZN14MainMenuScreen6OnExitEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnExit()
    {"_ZN10MenuScreen8DrawBackEb", "_ZTV10MenuScreen", "B", 16, 24}, // MenuScreen::DrawBack(bool)
    {"_ZN10MenuScreen8DrawQuadE9CVector2DS0_5CRGBA", "_ZTV10MenuScreen", "WWR", 16, 24}, // MenuScreen::DrawQuad(CVector2D, CVector2D, CRGBA)
    {"_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA", "_ZTV10MenuScreen", "WWr", 16, 24}, // MenuScreen::DrawQuad(CVector2D, CVector2D, CRGBA*)
    {"_ZN10MenuScreen8DrawQuadEP9CVector2DP5CRGBA", "_ZTV10MenuScreen", "xr", 16, 24}, // MenuScreen::DrawQuad(CVector2D*, CRGBA*)
    {"_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb", "_ZTV10MenuScreen", "WWFBIB", 16, 24}, // MenuScreen::DrawSlider(CVector2D, CVector2D, float, bool, unsigned char, bool)
    {"_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_", "_ZTV10MenuScreen", "tRWWWW", 16, 24}, // MenuScreen::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, CVector2D, CVector2D)
    {"_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b", "_ZTV10MenuScreen", "tRWWB", 16, 24}, // MenuScreen::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, bool)
    {"_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBAb", "_ZTV10MenuScreen", "txxrB", 16, 24}, // MenuScreen::DrawSprite(RwTexture*, CVector2D*, CVector2D*, CRGBA*, bool)
    {"_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b", "_ZTV10MenuScreen", "sIIRBWWB", 8, 24}, // MenuScreen::DrawText(char const*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool)
    {"_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b", "_ZTV10MenuScreen", "gIIRBWWB", 8, 24}, // MenuScreen::DrawText(unsigned short*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool)
    {"_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi", "_ZTV10MenuScreen", "gIIRBWWBy", 8, 24}, // MenuScreen::DrawTextDirect(unsigned short*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool, int*)
    {"_ZN10MenuScreen9PopScreenEb", "_ZTV10MenuScreen", "B", 17, 0}, // MenuScreen::PopScreen(bool)
    {"_ZN10MobileMenu9AddScreenEP10MenuScreenb", "_ZTV10MobileMenu", "eB", 16, 208}, // MobileMenu::AddScreen(MenuScreen*, bool)
    {"_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA", "_ZTV10MobileMenu", "WWr", 17, 0}, // MobileMenu::DrawQuad(CVector2D, CVector2D, CRGBA*)
    {"_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA", "_ZTV10MobileMenu", "xr", 17, 0}, // MobileMenu::DrawQuad(CVector2D*, CRGBA*)
    {"_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_", "_ZTV10MobileMenu", "tRWW", 17, 0}, // MobileMenu::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D)
    {"_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_", "_ZTV10MobileMenu", "tRWWWW", 17, 0}, // MobileMenu::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, CVector2D, CVector2D)
    {"_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA", "_ZTV10MobileMenu", "txxr", 17, 0}, // MobileMenu::DrawSprite(RwTexture*, CVector2D*, CVector2D*, CRGBA*)
    {"_ZN10MobileMenu4ExitEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Exit()
    {"_ZN10MobileMenu15InitForDownloadEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForDownload()
    {"_ZN10MobileMenu10InitForNagEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForNag()
    {"_ZN10MobileMenu12InitForPauseEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForPause()
    {"_ZN10MobileMenu12InitForRetryEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForRetry()
    {"_ZN10MobileMenu11InitForSaveEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForSave()
    {"_ZN10MobileMenu16InitForSignedOutEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForSignedOut()
    {"_ZN10MobileMenu12InitForTitleEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForTitle()
    {"_ZN10MobileMenu10InitializeEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Initialize()
    {"_ZN10MobileMenu4LoadEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Load()
    {"_ZN10MobileMenu10LoadFailedEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::LoadFailed()
    {"_ZN10MobileMenu15PrepareToRenderEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::PrepareToRender()
    {"_ZN10MobileMenu15RemoveTopScreenEbb", "_ZTV10MobileMenu", "BB", 16, 208}, // MobileMenu::RemoveTopScreen(bool, bool)
    {"_ZN10MobileMenu6RenderEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Render()
    {"_ZN10MobileMenu10SaveFailedEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::SaveFailed()
    {"_ZN10MobileMenu6UnloadEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Unload()
    {"_ZN10MobileMenu14UpdateDownloadEib", "_ZTV10MobileMenu", "IB", 16, 208}, // MobileMenu::UpdateDownload(int, bool)
    {"_ZN14MobileSettings10InitializeEv", "_ZTV14MobileSettings", "", 17, 0}, // MobileSettings::Initialize()
    {"_ZN14MobileSettings12LoadFromFileEy", "_ZTV14MobileSettings", "I", 17, 0}, // MobileSettings::LoadFromFile(unsigned long long)
    {"_ZN14MobileSettings10SaveToFileEy", "_ZTV14MobileSettings", "I", 17, 0}, // MobileSettings::SaveToFile(unsigned long long)
    {"_ZN14MobileSettings19SetRendererDefaultsEv", "_ZTV14MobileSettings", "", 17, 0}, // MobileSettings::SetRendererDefaults()
    {"_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv", "_ZTVN10SaveScreen19SaveScreenSelectionE", "a", 17, 0}, // SaveScreen::SaveScreenSelection::ConfirmSave(void*)
    {"_ZN10SaveScreen19SaveScreenSelection4SaveEv", "_ZTVN10SaveScreen19SaveScreenSelectionE", "", 16, 32}, // SaveScreen::SaveScreenSelection::Save()
    {"_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv", "_ZTVN10SaveScreen19SaveScreenSelectionE", "a", 17, 0}, // SaveScreen::SaveScreenSelection::SaveFailed(void*)
    {"_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv", "_ZTV16SaveSelectScreen", "", 0, 96}, // SaveSelectScreen::IsSaveLoadDeleteScreen()
    {"_ZN16SaveSelectScreen6RenderEi", "_ZTV16SaveSelectScreen", "I", 16, 96}, // SaveSelectScreen::Render(int)
    {"_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f", "_ZTVN12SelectScreen13MenuSelectionE", "eWWF", 16, 16}, // SelectScreen::MenuSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f", "_ZTVN12SelectScreen16SettingSelectionE", "eWWF", 16, 40}, // SelectScreen::SettingSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN12SelectScreen6RenderEi", "_ZTV12SelectScreen", "I", 16, 72}, // SelectScreen::Render(int)
    {"_ZN14SettingsScreen16OnDisplayOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnDisplayOptions()
    {"_ZN15StartGameScreen10OnLoadGameEv", "_ZTV15StartGameScreen", "", 17, 0}, // StartGameScreen::OnLoadGame()
    {"_ZN11StatsScreen6RenderEi", "_ZTV11StatsScreen", "I", 16, 88}, // StatsScreen::Render(int)
    {"_ZN11YesNoScreen6RenderEi", "_ZTV11YesNoScreen", "I", 16, 128}, // YesNoScreen::Render(int)
};

void runCase(dt::Ctx& c, int first, int count) {
    static Guards g;
    g.installGlobals(c);
    for (int i = 0; i < count; ++i) runEntry(c, kEntries[first + i], g);
    g.restoreGlobals();
}

} // namespace

DT_TEST(hud_wave15, hud_w15_0,
        "_Z14AddAmazonFilesb",
        "_Z11AddMenuStat8MenuStati",
        "_Z11BackPressedv",
        "_Z19CachePlayerControlsv",
        "_Z18CalculateMapLimitsPfS_S_S_",
        "_Z14DoProfileStatsv",
        "_Z8DownHeldv",
        "_Z11DownPressedv") {
    runCase(c, 0, 8);
}

DT_TEST(hud_wave15, hud_w15_1,
        "_Z15EnterGameFromSCv",
        "_Z19GetTitleSafeFontTopv",
        "_Z12IsWideScreenv",
        "_Z8LeftHeldv",
        "_Z11LeftPressedv",
        "_Z12MenuToScreenRK9CVector2D",
        "_Z23Menu_ApplyAudioSettingsv",
        "_Z18Menu_ApplyLanguagev") {
    runCase(c, 8, 8);
}

DT_TEST(hud_wave15, hud_w15_2,
        "_Z21Menu_DontRetryMissionPv",
        "_Z18Menu_IsPlayingGameb",
        "_Z12Menu_NewGamev",
        "_Z13Menu_RateGamePv",
        "_Z11Menu_Resumev",
        "_Z17Menu_RetryMissionv",
        "_Z24Menu_RetryMissionWrappedPv",
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 16, 8);
}

DT_TEST(hud_wave15, hud_w15_3,
        "_Z21Menu_SwitchOnFromGamev",
        "_Z21OS_ApplicationPreinitv",
        "_Z13PS3MenuActivev",
        "_Z14PlaceRedMarkerb",
        "_Z14PointerClickedv",
        "_Z9RightHeldv",
        "_Z12RightPressedv",
        "_Z20SCSetCurrentLangaugePKc") {
    runCase(c, 24, 8);
}

DT_TEST(hud_wave15, hud_w15_4,
        "_Z12ScreenToMenuRK9CVector2D",
        "_Z14ScrollDownHeldv",
        "_Z14ScrollLeftHeldv",
        "_Z15ScrollRightHeldv",
        "_Z12ScrollUpHeldv",
        "_Z13SelectPressedv",
        "_Z16SendLanguageToSCv",
        "_Z7SetVertiffffRK5CRGBA") {
    runCase(c, 32, 8);
}

DT_TEST(hud_wave15, hud_w15_5,
        "_Z6UpHeldv",
        "_Z9UpPressedv",
        "_Z17UseHiDetailPlayerv",
        "_Z11VectorInBox9CVector2DS_S_",
        "_Z11updateUsageb",
        "_ZN11AudioScreenC2Ev",
        "_ZN11AudioScreen14RadioSelectionC2Ev",
        "_ZN11AudioScreen14RadioSelectionD2Ev") {
    runCase(c, 40, 8);
}

DT_TEST(hud_wave15, hud_w15_6,
        "_ZN11BriefScreenC2Ev",
        "_ZN11BriefScreen18ComputeTotalHeightEv",
        "_ZN14CAdjustableHUDC1Ev",
        "_ZN14CAdjustableHUDC2Ev",
        "_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df",
        "_ZN14CAdjustableHUD16GetTopAreaHeightEv",
        "_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_",
        "_ZN14CAdjustableHUDD1Ev") {
    runCase(c, 48, 8);
}

DT_TEST(hud_wave15, hud_w15_7,
        "_ZN14CAdjustableHUDD2Ev",
        "_ZN4CHIDC2Ev",
        "_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_",
        "_ZN4CHID12GetInputTypeEv",
        "_ZN4CHID16GetMappingByNameEPKc",
        "_ZN4CHID16GetMappingWeightE10HIDMapping",
        "_ZN4CHID10ImplementsE10HIDMapping",
        "_ZN4CHID14IsDoubleTappedE10HIDMapping") {
    runCase(c, 56, 8);
}

DT_TEST(hud_wave15, hud_w15_8,
        "_ZN4CHID13IsJustPressedE10HIDMapping",
        "_ZN4CHID9IsPressedE10HIDMappingPf",
        "_ZN4CHID17IsPressedNegativeE10HIDMapping",
        "_ZN4CHID17IsPressedPositiveE10HIDMapping",
        "_ZN4CHID10IsReleasedE10HIDMapping",
        "_ZN4CHID18IsReleasedNegativeE10HIDMapping",
        "_ZN4CHID18IsReleasedPositiveE10HIDMapping",
        "_ZN4CHID15MappingIsAnalogE10HIDMapping") {
    runCase(c, 64, 8);
}

DT_TEST(hud_wave15, hud_w15_9,
        "_ZN4CHID8ReplacesE10HIDMapping",
        "_ZN4CHID27Use360ClassicVitalStatsHackEv",
        "_ZN12CHIDJoystick10AddMappingEi10HIDMapping",
        "_ZN12CHIDJoystickC2EPKc",
        "_ZN12CHIDJoystick25InternalCacheAnalogValuesEj",
        "_ZN12CHIDJoystick21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_",
        "_ZN12CHIDJoystick22InternalIsDoubleTappedE10HIDMapping",
        "_ZN12CHIDJoystick21InternalIsJustPressedE10HIDMapping") {
    runCase(c, 72, 8);
}

DT_TEST(hud_wave15, hud_w15_10,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf",
        "_ZN12CHIDJoystick18InternalIsReleasedE10HIDMapping",
        "_ZN12CHIDJoystick26InternalIsReleasedPositiveE10HIDMapping",
        "_ZN12CHIDJoystick16InternalReplacesE10HIDMapping",
        "_ZN18CHIDJoystickAmazonC1EPKc",
        "_ZN18CHIDJoystickAmazonC2EPKc",
        "_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb",
        "_ZN21CHIDJoystickAndroidTVC1EPKc") {
    runCase(c, 80, 8);
}

DT_TEST(hud_wave15, hud_w15_11,
        "_ZN21CHIDJoystickAndroidTVC2EPKc",
        "_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb",
        "_ZN23CHIDJoystickIOSExtendedC1EPKc",
        "_ZN23CHIDJoystickIOSExtendedC2EPKc",
        "_ZN21CHIDJoystickIOSSimpleC1EPKc",
        "_ZN21CHIDJoystickIOSSimpleC2EPKc",
        "_ZN22CHIDJoystickMogaPocketC1EPKc",
        "_ZN22CHIDJoystickMogaPocketC2EPKc") {
    runCase(c, 88, 8);
}

DT_TEST(hud_wave15, hud_w15_12,
        "_ZN19CHIDJoystickMogaProC1EPKc",
        "_ZN19CHIDJoystickMogaProC2EPKc",
        "_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb",
        "_ZN15CHIDJoystickPS3C1EPKc",
        "_ZN15CHIDJoystickPS3C2EPKc",
        "_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb",
        "_ZN19CHIDJoystickXbox360C1EPKc",
        "_ZN19CHIDJoystickXbox360C2EPKc") {
    runCase(c, 96, 8);
}

DT_TEST(hud_wave15, hud_w15_13,
        "_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb",
        "_ZN27CHIDJoystickXbox360StandardC1EPKc",
        "_ZN27CHIDJoystickXbox360StandardC2EPKc",
        "_ZN27CHIDJoystickXbox360Standard18FindUVsFromMappingEPKc10HIDMappingb",
        "_ZN12CHIDKeyboard10AddMappingE13OSKeyboardKey10HIDMappingb12MouseButtons",
        "_ZN12CHIDKeyboardC2EPKc",
        "_ZN12CHIDKeyboard25InternalCacheAnalogValuesEj",
        "_ZN12CHIDKeyboard21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_") {
    runCase(c, 104, 8);
}

DT_TEST(hud_wave15, hud_w15_14,
        "_ZN12CHIDKeyboard22InternalIsDoubleTappedE10HIDMapping",
        "_ZN12CHIDKeyboard21InternalIsJustPressedE10HIDMapping",
        "_ZN12CHIDKeyboard17InternalIsPressedE10HIDMappingPf",
        "_ZN12CHIDKeyboard18InternalIsReleasedE10HIDMapping",
        "_ZN12CHIDKeyboard16InternalReplacesE10HIDMapping",
        "_ZN14CHIDKeyboardPCC1EPKc",
        "_ZN14CHIDKeyboardPCC2EPKc",
        "_ZN14CHIDKeyboardPC17DoDefaultMappingsEv") {
    runCase(c, 112, 8);
}

DT_TEST(hud_wave15, hud_w15_15,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj",
        "_ZN14CLoadingScreen12GetClockTimeEb",
        "_ZN12CMenuManager21AdditionalOptionInputEPhS0_",
        "_ZN12CMenuManagerC1Ev",
        "_ZN12CMenuManagerC2Ev",
        "_ZN12CMenuManager18CentreMousePointerEv",
        "_ZN12CMenuManager14ChangeLanguageEa",
        "_ZN12CMenuManager22GetNumberOfMenuOptionsEv") {
    runCase(c, 120, 8);
}

DT_TEST(hud_wave15, hud_w15_16,
        "_ZN12CMenuManager18HasLanguageChangedEv",
        "_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_",
        "_ZN12CMenuManager13MessageScreenEPcbb",
        "_ZN12CMenuManager10PrintBriefEv",
        "_ZN12CMenuManager21PrintRadioStationListEv",
        "_ZN12CMenuManager10PrintStatsEv",
        "_ZN12CMenuManager23RedefineScreenUserInputEPhS0_",
        "_ZN12CMenuManager19ScrollRadioStationsEa") {
    runCase(c, 128, 8);
}

DT_TEST(hud_wave15, hud_w15_17,
        "_ZN12CMenuManager21SetDefaultPreferencesEa",
        "_ZN12CMenuManager13SetHelperTextEi",
        "_ZN12CMenuManager18SmallMessageScreenEPKc",
        "_ZN12CMenuManager8StretchXEf",
        "_ZN12CMenuManager8StretchYEf",
        "_ZN12CMenuManager17SwapTexturesRoundEh",
        "_ZN12CMenuManager18SwitchMenuOnAndOffEv",
        "_ZN12CMenuManager17SwitchToNewScreenEa") {
    runCase(c, 136, 8);
}

DT_TEST(hud_wave15, hud_w15_18,
        "_ZN12CMenuManager9UserInputEv",
        "_ZN12CMenuManagerD1Ev",
        "_ZN12CMenuManagerD2Ev",
        "_ZN11CMenuSystem22FillGridWithCarColoursEh",
        "_ZN11CMenuSystem21FindCarColourFromGridEhh",
        "_ZN11CMenuSystem20GetCarColourFromGridEhh",
        "_ZN11CMenuSystem15GetMenuPositionEhPfS0_",
        "_ZN11CMenuSystem16HighlightOneItemEhhh") {
    runCase(c, 144, 8);
}

DT_TEST(hud_wave15, hud_w15_19,
        "_ZN11CMenuSystem5InputEh",
        "_ZN11CMenuSystem13InputGridMenuEh",
        "_ZN11CMenuSystem17InputStandardMenuEh",
        "_ZN11CMenuSystem17IsCarColourInGridEhh",
        "_ZN11CMenuSystem17SetActiveMenuItemEha",
        "_ZN11CMenuSystem15SetColumnHeaderEhhPc",
        "_ZN11CMenuSystem20SetColumnOrientationEhhh",
        "_ZN11CMenuSystem14SetColumnWidthEhht") {
    runCase(c, 152, 8);
}

DT_TEST(hud_wave15, hud_w15_20,
        "_ZN11CMenuSystem12SetDPadInputEhh",
        "_ZN11CMenuSystem20SetHeaderOrientationEhhh",
        "_ZN11CMenuSystem13SwitchOffMenuEh",
        "_ZN6CRadar26SetMapCentreToPlayerCoordsEv",
        "_ZN6CRadar18SetupAirstripBlipsEv",
        "_ZN5CTextC1Ev",
        "_ZN5CTextC2Ev",
        "_ZN5CTextD1Ev") {
    runCase(c, 160, 8);
}

DT_TEST(hud_wave15, hud_w15_21,
        "_ZN5CTextD2Ev",
        "_ZN15CTouchInterface11DebugReloadEv",
        "_ZN15CTouchInterface18SetupLayoutObjectsEv",
        "_ZN15CTouchInterface17SetupSteeringModeEv",
        "_ZN15CTouchInterface12VisualizeAllEb",
        "_ZN7CWidget9VisualizeEv",
        "_ZN21CWidgetButtonAnimatedD2Ev",
        "_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition") {
    runCase(c, 168, 8);
}

DT_TEST(hud_wave15, hud_w15_22,
        "_ZN21CWidgetButtonEnterCarC2EPKcRK14WidgetPosition",
        "_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori",
        "_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition",
        "_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition",
        "_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition",
        "_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition") {
    runCase(c, 176, 8);
}

DT_TEST(hud_wave15, hud_w15_23,
        "_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition",
        "_ZN15CWidgetHelpTextC2EPKcRK14WidgetPosition",
        "_ZN15CWidgetHelpText18ConditionSatisfiedEj",
        "_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj",
        "_ZN15CWidgetHelpText12SetFontPropsEPt",
        "_ZN15CWidgetHelpText11UseTopStyleEv",
        "_ZN15CWidgetHelpText9VisualizeEv",
        "_ZN15CWidgetHelpTextD1Ev") {
    runCase(c, 184, 8);
}

DT_TEST(hud_wave15, hud_w15_24,
        "_ZN15CWidgetHelpTextD2Ev",
        "_ZN11CWidgetList7AddItemEPKcS1_",
        "_ZN11CWidgetList15AlphabetizeSortEPKvS1_",
        "_ZN11CWidgetList11AlphebetizeEPPKci",
        "_ZN11CWidgetListC2EPKcRK14WidgetPositionPS1_ibbb",
        "_ZN11CWidgetList15GetAlphaAtIndexEi",
        "_ZN11CWidgetList16GetSelectedEntryEPc",
        "_ZN11CWidgetList10IsReleasedEP9CVector2D") {
    runCase(c, 192, 8);
}

DT_TEST(hud_wave15, hud_w15_25,
        "_ZN11CWidgetList12IsSwipedLeftEv",
        "_ZN11CWidgetList13IsSwipedRightEv",
        "_ZN11CWidgetList15ShrinkTextToFitEf",
        "_ZN11CWidgetList9VisualizeEv",
        "_ZN15CWidgetListShop7AddItemEPKcS1_",
        "_ZN15CWidgetListShop11AssignImageEi",
        "_ZN15CWidgetListShop12AssignImagesEv",
        "_ZN15CWidgetListShopC1EPKcS1_RK14WidgetPositionPS1_ib") {
    runCase(c, 200, 8);
}

DT_TEST(hud_wave15, hud_w15_26,
        "_ZN15CWidgetListShopC2EPKcS1_RK14WidgetPositionPS1_ib",
        "_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetPlayerInfo21CoordsAreInsideWidgetERK9CVector2Db",
        "_ZN17CWidgetPlayerInfo10IsHeldDownEv",
        "_ZN17CWidgetPlayerInfo12IsSwipedLeftEv",
        "_ZN17CWidgetPlayerInfo13IsSwipedRightEv",
        "_ZN12CWidgetRadarC1EPKcRK14WidgetPosition") {
    runCase(c, 208, 8);
}

DT_TEST(hud_wave15, hud_w15_27,
        "_ZN12CWidgetRadarC2EPKcRK14WidgetPosition",
        "_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping",
        "_ZN24CWidgetRegionArcadeStickC2EPKcRK14WidgetPositioni10HIDMapping",
        "_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition",
        "_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition",
        "_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition",
        "_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition") {
    runCase(c, 216, 8);
}

DT_TEST(hud_wave15, hud_w15_28,
        "_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition",
        "_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition",
        "_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition",
        "_ZN25CWidgetRegionRhythmSelectC1EPKcRK14WidgetPosition") {
    runCase(c, 224, 8);
}

DT_TEST(hud_wave15, hud_w15_29,
        "_ZN25CWidgetRegionRhythmSelectC2EPKcRK14WidgetPosition",
        "_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition",
        "_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition",
        "_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition",
        "_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition",
        "_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition",
        "_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition",
        "_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 232, 8);
}

DT_TEST(hud_wave15, hud_w15_30,
        "_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition",
        "_ZN13CWidgetReplayC1EPKcRK14WidgetPosition",
        "_ZN13CWidgetReplayC2EPKcRK14WidgetPosition",
        "_ZN19CWidgetRouletteSpinC1Ev",
        "_ZN19CWidgetRouletteSpinC2Ev",
        "_ZN19CWidgetRouletteSpin15SetWidgetValue2Eff",
        "_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_",
        "_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 240, 8);
}

DT_TEST(hud_wave15, hud_w15_31,
        "_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition",
        "_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition",
        "_ZN16CharSelectScreenC2EPKcb",
        "_ZN16CharSelectScreen11GetMenuLeftEv",
        "_ZN14ControlsScreenC2Ev",
        "_ZN14ControlsScreen15DoAdjustableHUDEP12SelectScreeni",
        "_ZN10FlowScreenC2Ebb",
        "_ZN10FlowScreen17SetPreviousScreenEP10MenuScreen") {
    runCase(c, 248, 8);
}

DT_TEST(hud_wave15, hud_w15_32,
        "_ZN10GameScreenC2Ev",
        "_ZN22KeyboardControlsScreen16DoOnFootMappingsEv",
        "_ZN22KeyboardControlsScreen17DoVehicleMappingsEv",
        "_ZN22KeyboardControlsScreen7GetEndYEv",
        "_ZN22KeyboardControlsScreen17GetMappingFromTagEPKc",
        "_ZN22KeyboardControlsScreen11GetMenuLeftEv",
        "_ZN22KeyboardControlsScreen14GetScissorRectEv",
        "_ZN22KeyboardControlsScreen10GetScrollYEv") {
    runCase(c, 256, 8);
}

DT_TEST(hud_wave15, hud_w15_33,
        "_ZN22KeyboardControlsScreen8GetYSizeEi",
        "_ZN22KeyboardControlsScreen19IsConflictedControlEPKc",
        "_ZN22KeyboardControlsScreen11IsScrollingEv",
        "_ZN22KeyboardControlsScreenC2Ev",
        "_ZN22KeyboardControlsScreen14LoopSelectionsEv",
        "_ZN22KeyboardControlsScreen15ManageScrollingEf",
        "_ZN22KeyboardControlsScreen8RemapKeyE13OSKeyboardKey12MouseButtons",
        "_ZN22KeyboardControlsScreen12WhitelistAddE10HIDMappingS0_") {
    runCase(c, 264, 8);
}

DT_TEST(hud_wave15, hud_w15_34,
        "_ZN22KeyboardControlsScreenD2Ev",
        "_ZN14LanguageScreen7EnglishEP12SelectScreeni",
        "_ZN14LanguageScreen6FrenchEP12SelectScreeni",
        "_ZN14LanguageScreen6GermanEP12SelectScreeni",
        "_ZN14LanguageScreen7ItalianEP12SelectScreeni",
        "_ZN14LanguageScreen8JapeneseEP12SelectScreeni",
        "_ZN14LanguageScreenC2Ev",
        "_ZN14LanguageScreen7RussianEP12SelectScreeni") {
    runCase(c, 272, 8);
}

DT_TEST(hud_wave15, hud_w15_35,
        "_ZN14LanguageScreen7SpanishEP12SelectScreeni",
        "_ZN14MainMenuScreen11AddAllItemsEv",
        "_ZN10MenuScreenC2Eb",
        "_ZN10MobileMenu17GetRandomBGCoordsEv",
        "_ZN14MobileSettings14GetMaxResWidthEv",
        "_ZN8OkScreen6OkFuncEP12SelectScreeni",
        "_ZN16SaveSelectScreen13SaveSelection8GetColorEv",
        "_ZN16SaveSelectScreen13SaveSelection8GetTitleEv") {
    runCase(c, 280, 8);
}

DT_TEST(hud_wave15, hud_w15_36,
        "_ZN14SettingsScreenC2Ev",
        "_ZN11StatsScreen12GetMenuRightEv",
        "_ZN11StatsScreen8StatsCatEP12SelectScreeni",
        "_ZN11StatsScreenC2Ev",
        "_ZN9Telemetry13SendTelemetryEv",
        "_ZN11YesNoScreen6NoFuncEP12SelectScreeni",
        "_ZN11YesNoScreen7YesFuncEP12SelectScreeni",
        "_Z14ClearMenuStatsv") {
    runCase(c, 288, 8);
}

DT_TEST(hud_wave15, hud_w15_37,
        "_Z15Menu_ClearSlotsv",
        "_Z15Menu_DeleteSloti",
        "_Z14Menu_MapUpdatef",
        "_Z14Menu_PauseGameb",
        "_ZL11OnSelectKeyP12SelectScreeni",
        "_Z18ProcessMapTeleportbf",
        "_Z18ProcessShaderCachev",
        "_Z21RestorePlayerControlsv") {
    runCase(c, 296, 8);
}

DT_TEST(hud_wave15, hud_w15_38,
        "_Z26SettingsBeforeStartingGamev",
        "_Z13UpdateMapAreab",
        "_Z15UpdateTelemetryv",
        "_ZN11AudioScreen14RadioSelection11HandleInputEP12SelectScreenf",
        "_ZN11AudioScreen6OnBackEv",
        "_ZN11AudioScreen17OnRestoreDefaultsEP12SelectScreeni",
        "_ZN11AudioScreen6UpdateEf",
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 304, 8);
}

DT_TEST(hud_wave15, hud_w15_39,
        "_ZN14CAdjustableHUD13EnableButtonsEv",
        "_ZN14CAdjustableHUD22RestoreButtonPositionsEv",
        "_ZN14CAdjustableHUD15RestoreDefaultsEv",
        "_ZN14CAdjustableHUD6ToggleEv",
        "_ZN14CAdjustableHUD6UpdateEv",
        "_ZN4CHID19CheckForInputChangeEv",
        "_ZN4CHID15FlushQueuedTextEv",
        "_ZN4CHID16RemoveQueuedTextEv") {
    runCase(c, 312, 8);
}

DT_TEST(hud_wave15, hud_w15_40,
        "_ZN4CHID6UpdateEv",
        "_ZN12CHIDJoystick14InternalUpdateEv",
        "_ZN12CHIDKeyboard23InternalFlushQueuedTextEv",
        "_ZN12CHIDKeyboard24InternalRemoveQueuedTextEv",
        "_ZN12CHIDKeyboard22RestoreDefaultMappingsEv",
        "_ZN4CHud8ShutdownEv",
        "_ZN14CLoadingScreen8ContinueEv",
        "_ZN14CLoadingScreen5PauseEv") {
    runCase(c, 320, 8);
}

DT_TEST(hud_wave15, hud_w15_41,
        "_ZN14CLoadingScreen8ShutdownEb",
        "_ZN14CLoadingScreen11StartFadingEv",
        "_ZN14CLoadingScreen6UpdateEv",
        "_ZN12CMenuManager21CheckCodesForControlsEi",
        "_ZN12CMenuManager22CheckFrontEndDownInputEv",
        "_ZN12CMenuManager22CheckFrontEndLeftInputEv",
        "_ZN12CMenuManager23CheckFrontEndRightInputEv",
        "_ZN12CMenuManager20CheckFrontEndUpInputEv") {
    runCase(c, 328, 8);
}

DT_TEST(hud_wave15, hud_w15_42,
        "_ZN12CMenuManager10CheckHoverEiiii",
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv",
        "_ZN12CMenuManager25CheckRedefineControlInputEv",
        "_ZN12CMenuManager19CheckSliderMovementEa",
        "_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv",
        "_ZN12CMenuManager7ProcessEv",
        "_ZN12CMenuManager18ProcessFileActionsEv",
        "_ZN12CMenuManager18ProcessMenuOptionsEaPhh") {
    runCase(c, 336, 8);
}

DT_TEST(hud_wave15, hud_w15_43,
        "_ZN12CMenuManager25ProcessMissionPackNewGameEv",
        "_ZN12CMenuManager20ProcessPCMenuOptionsEah",
        "_ZN12CMenuManager16ProcessUserInputEhhhha",
        "_ZN12CMenuManager15ResetHelperTextEv",
        "_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh",
        "_ZN11CMenuSystem15ActivateOneItemEhhh",
        "_ZN11CMenuSystem14CheckForAcceptEh",
        "_ZN11CMenuSystem16CheckForSelectedEh") {
    runCase(c, 344, 8);
}

DT_TEST(hud_wave15, hud_w15_44,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh",
        "_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_",
        "_ZN11CMenuSystem17InsertOneMenuItemEhhhPc",
        "_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii",
        "_ZN11CMenuSystem7ProcessEa",
        "_ZN15CTouchInterface9CreateAllEv",
        "_ZN15CTouchInterface6UpdateEv",
        "_ZN19CWidgetButtonAttack6UpdateEv") {
    runCase(c, 352, 8);
}

DT_TEST(hud_wave15, hud_w15_45,
        "_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj",
        "_ZN15CWidgetHelpText10ClearQueueEb",
        "_ZN15CWidgetHelpText20GetNumQueuedMessagesEv",
        "_ZN15CWidgetHelpText14IsStringQueuedEPt",
        "_ZN15CWidgetHelpText7ProcessEv",
        "_ZN15CWidgetHelpText21ProcessMidScreenStyleEv",
        "_ZN15CWidgetHelpText15ProcessTopStyleEv",
        "_ZN15CWidgetHelpText6UpdateEv") {
    runCase(c, 360, 8);
}

DT_TEST(hud_wave15, hud_w15_46,
        "_ZN11CWidgetList6UpdateEv",
        "_ZN15CWidgetListShop6UpdateEv",
        "_ZN17CWidgetPlayerInfo6UpdateEv",
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv",
        "_ZN19CWidgetRegionSprint6UpdateEv",
        "_ZN13CWidgetReplay18ForceStopRecordingEv",
        "_ZN13CWidgetReplay6UpdateEv",
        "_ZN19CWidgetRouletteSpin6UpdateEv") {
    runCase(c, 368, 8);
}

DT_TEST(hud_wave15, hud_w15_47,
        "_ZN16CharSelectScreen6UpdateEf",
        "_ZN18ConfirmationScreen9GetStartYEv",
        "_ZN14ControlsScreen18OnKeyboardControlsEP12SelectScreeni",
        "_ZN12DeleteScreen21DeleteScreenSelection13ConfirmDeleteEPv",
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf",
        "_ZN14DownloadScreen6OnBackEv",
        "_ZN10FlowScreen8OnBriefsEv",
        "_ZN10FlowScreen7OnStatsEv") {
    runCase(c, 376, 8);
}

DT_TEST(hud_wave15, hud_w15_48,
        "_ZN10FlowScreen6UpdateEf",
        "_ZN22KeyboardControlsScreen9GetStartYEv",
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf",
        "_ZN22KeyboardControlsScreen6OnBackEv",
        "_ZN22KeyboardControlsScreen6UpdateEf",
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf",
        "_ZN14MainMenuScreen6OnBackEv",
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 384, 8);
}

DT_TEST(hud_wave15, hud_w15_49,
        "_ZN14MainMenuScreen10OnSettingsEv",
        "_ZN14MainMenuScreen11OnStartGameEv",
        "_ZN14MainMenuScreen6UpdateEf",
        "_ZN10MobileMenu13PopAllScreensEv",
        "_ZN10MobileMenu14ProcessPendingEv",
        "_ZN10MobileMenu6UpdateEv",
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf",
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 392, 8);
}

DT_TEST(hud_wave15, hud_w15_50,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f",
        "_ZN12SelectScreen12OnSocialClubEPS_i",
        "_ZN12SelectScreen6UpdateEf",
        "_ZN14SettingsScreen16OnAdjustControlsEv",
        "_ZN14SettingsScreen6OnBackEv",
        "_ZN14SettingsScreen13OnGameOptionsEv",
        "_ZN14SettingsScreen17OnLanguageOptionsEv",
        "_ZN14SettingsScreen14OnSoundOptionsEv") {
    runCase(c, 400, 8);
}

DT_TEST(hud_wave15, hud_w15_51,
        "_ZN15StartGameScreen12OnDeleteGameEv",
        "_ZN15StartGameScreen14OnNewGameCheckEv",
        "_ZN11StatsScreen6UpdateEf",
        "_Z15AddSCCloudWatchv",
        "_Z14AllowNagScreenv",
        "_Z14DestroyTextureRP9RwTexture",
        "_Z14DownloadThreadPv",
        "_Z19GetDownloadFilenamei") {
    runCase(c, 408, 8);
}

DT_TEST(hud_wave15, hud_w15_52,
        "_Z10GetTexturePKc",
        "_Z15InitProfileDatav",
        "_Z11IsCloudSloti",
        "_Z16IsFileDownloadedi",
        "_Z18IsSCCloudAvailablev",
        "_Z13IsSCCloudFreev",
        "_Z13LoadMenuStatsPv",
        "_Z14LoadMenuValuesPv") {
    runCase(c, 416, 8);
}

DT_TEST(hud_wave15, hud_w15_53,
        "_Z13LoadOtherDataPv",
        "_Z13LoadTelemetryv",
        "_Z9LoadUsagePv",
        "_Z19Menu_DrawLoadScreenbi",
        "_Z17Menu_LoadFailedOKPv",
        "_Z17Menu_LoadSettingsv",
        "_Z13Menu_LoadSloti",
        "_Z17Menu_MapInitPausev") {
    runCase(c, 424, 8);
}

DT_TEST(hud_wave15, hud_w15_54,
        "_Z14Menu_MapRenderv",
        "_Z18Menu_PopulateSavesb",
        "_Z17Menu_SaveFailedOKPv",
        "_Z17Menu_SaveSettingsv",
        "_Z19NeedsAmazonDownloadv",
        "_Z23NewSCCloudSaveAvailablei",
        "_Z13PlayBackSoundv",
        "_Z14PlayErrorSoundv") {
    runCase(c, 432, 8);
}

DT_TEST(hud_wave15, hud_w15_55,
        "_Z12PlayNavSoundv",
        "_Z15PlaySelectSoundv",
        "_Z19ProcessDataDownloadv",
        "_Z22SCCloudSaveStateUpdatev",
        "_Z17SaveGameToSCCloudiPKci",
        "_Z13SaveMenuStatsPv",
        "_Z21SaveSCCloudGameToDiskiPvi",
        "_Z13SaveTelemetryv") {
    runCase(c, 440, 8);
}

DT_TEST(hud_wave15, hud_w15_56,
        "_Z9SaveUsagePv",
        "_Z17SetupDataDownloadv",
        "_Z13StartDownloadi",
        "_Z16UpdateCloudSavesv",
        "_Z14WriteCloudInfov",
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f",
        "_ZN11AudioScreen6RenderEi",
        "_ZN11BriefScreen8DrawBackEb") {
    runCase(c, 448, 8);
}

DT_TEST(hud_wave15, hud_w15_57,
        "_ZN11BriefScreen6RenderEi",
        "_ZN14CAdjustableHUD4DrawEv",
        "_ZN14CAdjustableHUD10SaveToDiskEv",
        "_ZN14CAdjustableHUD11SetTexturesEv",
        "_ZN4CHID12DrawHelpIconEPKc10HIDMappingfffib",
        "_ZN12CHIDJoystick20InternalDrawHelpIconEPKc10HIDMappingfffib",
        "_ZN12CHIDKeyboard20InternalDrawHelpIconEPKc10HIDMappingfffib",
        "_ZN12CHIDKeyboard20LoadMappingsFromDiskEb") {
    runCase(c, 456, 8);
}

DT_TEST(hud_wave15, hud_w15_58,
        "_ZN12CHIDKeyboard15QueueTextRenderE10HIDMappingfffib",
        "_ZN12CHIDKeyboard18SaveMappingsToDiskEv",
        "_ZN4CHud4DrawEv",
        "_ZN4CHud13DrawAfterFadeEv",
        "_ZN4CHud12DrawAreaNameEv",
        "_ZN4CHud23DrawBustedWastedMessageEv",
        "_ZN4CHud14DrawCrossHairsEv",
        "_ZN4CHud12DrawHelpTextEv") {
    runCase(c, 464, 8);
}

DT_TEST(hud_wave15, hud_w15_59,
        "_ZN4CHud17DrawMissionTimersEv",
        "_ZN4CHud16DrawMissionTitleEv",
        "_ZN4CHud17DrawOddJobMessageEh",
        "_ZN4CHud9DrawRadarEv",
        "_ZN4CHud14DrawScriptTextEh",
        "_ZN4CHud13DrawSubtitlesEv",
        "_ZN4CHud24DrawSuccessFailedMessageEv",
        "_ZN4CHud15DrawVehicleNameEv") {
    runCase(c, 472, 8);
}

DT_TEST(hud_wave15, hud_w15_60,
        "_ZN4CHud14DrawVitalStatsEv",
        "_ZN14CLoadingScreen14DisplayMessageEPKc",
        "_ZN14CLoadingScreen17DisplayNextSplashEv",
        "_ZN14CLoadingScreen15DisplayPCScreenEv",
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv",
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv",
        "_ZN14CLoadingScreen4InitEbb",
        "_ZN14CLoadingScreen12LoadSplashesEhh") {
    runCase(c, 480, 8);
}

DT_TEST(hud_wave15, hud_w15_61,
        "_ZN14CLoadingScreen14NewChunkLoadedEv",
        "_ZN14CLoadingScreen16RenderLoadingBarEv",
        "_ZN14CLoadingScreen12RenderSplashEv",
        "_ZN14CLoadingScreen15SetChunksToLoadEib",
        "_ZN14CLoadingScreen16SetLoadingBarMsgEPKcS1_",
        "_ZN12CMenuManager17DisplayHelperTextEPc",
        "_ZN12CMenuManager13DisplaySliderEffffffi",
        "_ZN12CMenuManager14DrawBackgroundEv") {
    runCase(c, 488, 8);
}

DT_TEST(hud_wave15, hud_w15_62,
        "_ZN12CMenuManager28DrawContollerScreenExtraTextEi",
        "_ZN12CMenuManager19DrawControllerBoundEtb",
        "_ZN12CMenuManager25DrawControllerSetupScreenEv",
        "_ZN12CMenuManager12DrawFrontEndEv",
        "_ZN12CMenuManager18DrawQuitGameScreenEv",
        "_ZN12CMenuManager17DrawStandardMenusEh",
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh",
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 496, 8);
}

DT_TEST(hud_wave15, hud_w15_63,
        "_ZN12CMenuManager10InitialiseEv",
        "_ZN12CMenuManager33InitialiseChangedLanguageSettingsEb",
        "_ZN12CMenuManager15LoadAllTexturesEv",
        "_ZN12CMenuManager12LoadSettingsEv",
        "_ZN12CMenuManager8PrintMapEv",
        "_ZN12CMenuManager16ProcessStreamingEh",
        "_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv",
        "_ZN12CMenuManager12SaveSettingsEv") {
    runCase(c, 504, 8);
}

DT_TEST(hud_wave15, hud_w15_64,
        "_ZN12CMenuManager15SaveStatsToFileEv",
        "_ZN12CMenuManager23SetFrontEndRenderStatesEv",
        "_ZN12CMenuManager14UnloadTexturesEv",
        "_ZN11CMenuSystem7DisplayEhh",
        "_ZN11CMenuSystem15DisplayGridMenuEhh",
        "_ZN11CMenuSystem19DisplayStandardMenuEhh",
        "_ZN11CMenuSystem10InitialiseEv",
        "_ZN6CRadar13Draw3dMarkersEv") {
    runCase(c, 512, 8);
}

DT_TEST(hud_wave15, hud_w15_65,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb",
        "_ZN6CRadar9DrawBlipsEf",
        "_ZN6CRadar13DrawCoordBlipEihif",
        "_ZN6CRadar14DrawEntityBlipEihif",
        "_ZN6CRadar10DrawLegendEiii",
        "_ZN6CRadar7DrawMapEv",
        "_ZN6CRadar20DrawRadarGangOverlayEb",
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 520, 8);
}

DT_TEST(hud_wave15, hud_w15_66,
        "_ZN6CRadar13DrawRadarMaskEv",
        "_ZN6CRadar16DrawRadarSectionEiii",
        "_ZN6CRadar19DrawRadarSectionMapEii5CRectf",
        "_ZN6CRadar15DrawRadarSpriteEtffh",
        "_ZN6CRadar23DrawRotatingRadarSpriteEP9CSprite2dffff5CRGBA",
        "_ZN6CRadar20DrawYouAreHereSpriteEff",
        "_ZN6CRadar15InitFrontEndMapEv",
        "_ZN6CRadar12LoadTexturesEv") {
    runCase(c, 528, 8);
}

DT_TEST(hud_wave15, hud_w15_67,
        "_ZN6CRadar15ShowRadarMarkerE7CVectorjf",
        "_ZN6CRadar14ShowRadarTraceEffjhhhh",
        "_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh",
        "_ZN6CRadar19StreamRadarSectionsEii",
        "_ZN5CText4LoadEh",
        "_ZN5CText19LoadMissionPackTextEv",
        "_ZN5CText15LoadMissionTextEPc",
        "_ZN5CText15ReadChunkHeaderEP11ChunkHeaderyPjh") {
    runCase(c, 536, 8);
}

DT_TEST(hud_wave15, hud_w15_68,
        "_ZN5CText6UnloadEh",
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb",
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb",
        "_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb",
        "_ZN15CTouchInterface20CreateTapMeterWidgetEv",
        "_ZN15CTouchInterface23CreateThumbCircleWidgetEv",
        "_ZN15CTouchInterface7DrawAllEb",
        "_ZN15CTouchInterface17LoadAllTextureDBsEv") {
    runCase(c, 544, 8);
}

DT_TEST(hud_wave15, hud_w15_69,
        "_ZN15CTouchInterface21LoadDefaultConfigFileEv",
        "_ZN15CTouchInterface12LoadFromFileEPKcb",
        "_ZN15CTouchInterface13LoadTextureDBEv",
        "_ZN15CTouchInterface17LoadTouchControlsEv",
        "_ZN15CTouchInterface19UnloadAllTextureDBsEv",
        "_ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime",
        "_ZN7CWidget10SetScissorER5CRect",
        "_ZN7CWidget16SetTextureStaticER9CSprite2dPc") {
    runCase(c, 552, 8);
}

DT_TEST(hud_wave15, hud_w15_70,
        "_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi",
        "_ZN15CWidgetHelpText10RenderStatEffbf",
        "_ZN15CWidgetHelpText14RenderTopStyleEv",
        "_ZN16CWidgetInfoFrame13RenderRowTextE5CRectPKcf",
        "_ZN11CWidgetList4DrawEv",
        "_ZN11CWidgetList14OnInitialTouchEv",
        "_ZN15CWidgetListShop4DrawEv",
        "_ZN15CWidgetListShop12LoadFromFileEv") {
    runCase(c, 560, 8);
}

DT_TEST(hud_wave15, hud_w15_71,
        "_ZN15CWidgetListText4DrawEv",
        "_ZN17CWidgetPlayerInfo4DrawEv",
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf",
        "_ZN17CWidgetPlayerInfo12DrawHelpIconEPKcfffi",
        "_ZN17CWidgetPlayerInfo10DrawWantedEv",
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf",
        "_ZN17CWidgetPlayerInfo14RenderArmorBarEif",
        "_ZN17CWidgetPlayerInfo15RenderBreathBarEif") {
    runCase(c, 568, 8);
}

DT_TEST(hud_wave15, hud_w15_72,
        "_ZN17CWidgetPlayerInfo15RenderHealthBarEif",
        "_ZN18CWidgetRaceResults15RenderTitleTextE5CRectf",
        "_ZN13CWidgetRacing13RenderRowTextEPKc5CRectS1_f",
        "_ZN13CWidgetRegion9DrawFrameEf5CRectf",
        "_ZN25CWidgetRegionRhythmSelect4DrawEv",
        "_ZN30CWidgetRegionSteeringSelection11DrawButtonsEv",
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawAdaptedButtonsEv",
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawClassicButtonsEv") {
    runCase(c, 576, 8);
}

DT_TEST(hud_wave15, hud_w15_73,
        "_ZN19CWidgetRouletteSpin4DrawEv",
        "_ZN12CWidgetWager13RenderRowTextEPtS0_5CRectif",
        "_ZN12CWidgetWager15RenderTitleTextE5CRectf",
        "_ZN16CharSelectScreen6RenderEi",
        "_ZN15CloudWaitScreen6RenderEi",
        "_ZN18ConfirmationScreen6RenderEi",
        "_ZN13DisplayScreenC2Ev",
        "_ZN14DownloadScreen14CancelDownloadEPv") {
    runCase(c, 584, 8);
}

DT_TEST(hud_wave15, hud_w15_74,
        "_ZN14DownloadScreenC2Ev",
        "_ZN14DownloadScreen6RenderEi",
        "_ZN14DownloadScreen13RetryDownloadEPv",
        "_ZN10FlowScreen17DrawFeatheredQuadEP9CVector2DP5CRGBA",
        "_ZN10FlowScreen6RenderEi",
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f",
        "_ZN22KeyboardControlsScreen6RenderEi",
        "_ZN10LoadScreen19LoadScreenSelection11ConfirmLoadEPv") {
    runCase(c, 592, 8);
}

DT_TEST(hud_wave15, hud_w15_75,
        "_ZN10LoadScreen19LoadScreenSelection4LoadEv",
        "_ZN10LoadScreen19LoadScreenSelection10LoadFailedEPv",
        "_ZN10LoadScreenC2Eb",
        "_ZN14MainMenuScreen9HasCPSaveEv",
        "_ZN14MainMenuScreen6OnExitEv",
        "_ZN10MenuScreen8DrawBackEb",
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_5CRGBA",
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 600, 8);
}

DT_TEST(hud_wave15, hud_w15_76,
        "_ZN10MenuScreen8DrawQuadEP9CVector2DP5CRGBA",
        "_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb",
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_",
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b",
        "_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBAb",
        "_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b",
        "_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b",
        "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi") {
    runCase(c, 608, 8);
}

DT_TEST(hud_wave15, hud_w15_77,
        "_ZN10MenuScreen9PopScreenEb",
        "_ZN10MobileMenu9AddScreenEP10MenuScreenb",
        "_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA",
        "_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA",
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_",
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_",
        "_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA",
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 616, 8);
}

DT_TEST(hud_wave15, hud_w15_78,
        "_ZN10MobileMenu15InitForDownloadEv",
        "_ZN10MobileMenu10InitForNagEv",
        "_ZN10MobileMenu12InitForPauseEv",
        "_ZN10MobileMenu12InitForRetryEv",
        "_ZN10MobileMenu11InitForSaveEv",
        "_ZN10MobileMenu16InitForSignedOutEv",
        "_ZN10MobileMenu12InitForTitleEv",
        "_ZN10MobileMenu10InitializeEv") {
    runCase(c, 624, 8);
}

DT_TEST(hud_wave15, hud_w15_79,
        "_ZN10MobileMenu4LoadEv",
        "_ZN10MobileMenu10LoadFailedEv",
        "_ZN10MobileMenu15PrepareToRenderEv",
        "_ZN10MobileMenu15RemoveTopScreenEbb",
        "_ZN10MobileMenu6RenderEv",
        "_ZN10MobileMenu10SaveFailedEv",
        "_ZN10MobileMenu6UnloadEv",
        "_ZN10MobileMenu14UpdateDownloadEib") {
    runCase(c, 632, 8);
}

DT_TEST(hud_wave15, hud_w15_80,
        "_ZN14MobileSettings10InitializeEv",
        "_ZN14MobileSettings12LoadFromFileEy",
        "_ZN14MobileSettings10SaveToFileEy",
        "_ZN14MobileSettings19SetRendererDefaultsEv",
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv",
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv",
        "_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv",
        "_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv") {
    runCase(c, 640, 8);
}

DT_TEST(hud_wave15, hud_w15_81,
        "_ZN16SaveSelectScreen6RenderEi",
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f",
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f",
        "_ZN12SelectScreen6RenderEi",
        "_ZN14SettingsScreen16OnDisplayOptionsEv",
        "_ZN15StartGameScreen10OnLoadGameEv",
        "_ZN11StatsScreen6RenderEi",
        "_ZN11YesNoScreen6RenderEi") {
    runCase(c, 648, 8);
}
