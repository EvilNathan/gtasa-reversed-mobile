// Differential A/B: HUD/FX pure math (no render/texture/device).
//
// Covered: CSprite2d rect/UV vertex calc + RotatePoint, CRGBA ctor +
// CHudColours alpha/pack accessors, stateless CFont measure/string
// helpers (incl. ParseToken ~h~ brighten = colour blend), FxSphere_c /
// FxPlane_c math, FxInterpInfo*_c particle interpolation, and
// FxInfo*_c::GetValue on hand-built objects.
//
// Adapter structs are local ABI mirrors (layouts from the source
// headers); no source header is included. Mangled names are copied
// verbatim from ledger/functions-arm64.csv. Only symbols actually
// called on both sides are listed in DT_TEST.
//
// Known state caveats (documented, not hidden):
// - CSprite2d::SetVertices(vertices,...) reads the NearScreenZ /
//   RecipNearClip globals for z/rhw; those globals are independent
//   in orig vs rev, so z/rhw are masked out of the cross-side
//   compare and only checked for within-side uniformity. Rect, UV
//   and colour fields are compared bitwise.
// - CFont::GetNextSpace reads Details.Style + language globals;
//   in a fresh process both sides are zero (Style != 2), giving the
//   ASCII scan path on both sides.
// - FxSphere_c ctor: orig leaves m_center uninitialised, rev zeroes
//   it (RwV3d NSDMI deviation documented in FxSphere.h), so the ctor
//   compare covers m_radius (untouched both sides) and
//   m_lastPlaneRejected only.
#include "../framework.h"

#include <limits>
#include <type_traits>

namespace {

// ---- ABI mirrors ----------------------------------------------------
// CRGBA: 4 bytes, user dtor => non-trivial for calls, so by-value
// returns use the x8 indirect-result register exactly like the
// original (Font.h/Sprite2d.h note). Dtor is inline-empty here so
// the adapter itself links.
struct RGBA {
    uint8_t r, g, b, a;
    ~RGBA() {}
};
static_assert(sizeof(RGBA) == 4, "CRGBA size");

struct Rect { float left, top, right, bottom; }; // CRect 0x10
struct Vec2 { float x, y; };                     // CVector2D 0x8

struct Vertex { // RwOpenGLVertex 0x1C
    float x, y, z, rhw;
    uint8_t r, g, b, a;
    float s, t;
};
static_assert(sizeof(Vertex) == 0x1C, "RwOpenGLVertex size");

struct Sphere { float cx, cy, cz, radius; int32_t lastPlaneRejected; };
static_assert(sizeof(Sphere) == 0x14, "FxSphere_c size");
struct Plane { float nx, ny, nz, dist; }; // FxPlane_c 0x10
static_assert(sizeof(Plane) == 0x10, "FxPlane_c size");

const float kInf = std::numeric_limits<float>::infinity();
const float kNaN = std::numeric_limits<float>::quiet_NaN();
const float kDenorm = std::numeric_limits<float>::denorm_min();

void fillSentinel(void* p, size_t n, unsigned char v = 0xA5) {
    std::memset(p, v, n);
}

// FxInterpInfo*_c object image (0x20): vptr 0x00, m_looped 0x08,
// m_numKeys 0x09, m_numAttribs 0x0A, m_times 0x10, m_keys 0x18.
// GetValue is called directly (non-virtual), so vptr stays null.
struct InterpObj {
    alignas(8) unsigned char buf[0x20];
    void init(uint8_t looped, int8_t numKeys, int8_t numAttribs,
              uint16_t* times, void* keys) {
        fillSentinel(buf, sizeof buf, 0);
        buf[0x08] = looped;
        buf[0x09] = static_cast<uint8_t>(numKeys);
        buf[0x0A] = static_cast<uint8_t>(numAttribs);
        std::memcpy(buf + 0x10, &times, sizeof times);
        std::memcpy(buf + 0x18, &keys, sizeof keys);
    }
};

// FxInfo*_c object image (0x30): base 0x10 (m_type 0x08,
// m_timeModeParticle 0x0A) + m_interpInfo at 0x10 (same field
// offsets as InterpObj shifted by 0x10).
struct FxInfoObj {
    alignas(8) unsigned char buf[0x30];
    void init(uint8_t timeMode, uint8_t looped, int8_t numKeys,
              int8_t numAttribs, uint16_t* times, void* keys) {
        fillSentinel(buf, sizeof buf, 0);
        buf[0x0A] = timeMode;
        buf[0x18] = looped;
        buf[0x19] = static_cast<uint8_t>(numKeys);
        buf[0x1A] = static_cast<uint8_t>(numAttribs);
        std::memcpy(buf + 0x20, &times, sizeof times);
        std::memcpy(buf + 0x28, &keys, sizeof keys);
    }
};

} // namespace

// ---- CSprite2d rect/UV calc + RotatePoint ---------------------------
DT_TEST(hud_fx, sprite2d_rect_uv,
        "_ZN9CSprite2d11SetVerticesEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_ffffffff",
        "_Z11RotatePointfff") {
    using SetVertsFn = void (*)(Vertex*, const Rect*, const RGBA*,
                                const RGBA*, const RGBA*, const RGBA*,
                                float, float, float, float,
                                float, float, float, float);
    using RotateFn = Vec2 (*)(float, float, float);
    SetVertsFn oS, rS;
    RotateFn oR, rR;
    if (!c.pair("_ZN9CSprite2d11SetVerticesEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_ffffffff", oS, rS)) return;
    if (!c.pair("_Z11RotatePointfff", oR, rR)) return;

    auto runVerts = [&](const Rect& rect, const RGBA cols[4],
                        const float uv[8], const char* what) {
        Vertex a[5], b[5]; // 5th vertex must stay untouched
        fillSentinel(a, sizeof a);
        fillSentinel(b, sizeof b);
        oS(a, &rect, &cols[0], &cols[1], &cols[2], &cols[3],
           uv[0], uv[1], uv[2], uv[3], uv[4], uv[5], uv[6], uv[7]);
        rS(b, &rect, &cols[0], &cols[1], &cols[2], &cols[3],
           uv[0], uv[1], uv[2], uv[3], uv[4], uv[5], uv[6], uv[7]);
        // z/rhw come from per-side globals: uniform within a side,
        // masked across sides (see header note).
        for (int i = 1; i < 4; ++i) {
            c.expectF32(a[0].z, a[i].z, "SetVertices orig z uniform");
            c.expectF32(a[0].rhw, a[i].rhw, "SetVertices orig rhw uniform");
            c.expectF32(b[0].z, b[i].z, "SetVertices rev z uniform");
            c.expectF32(b[0].rhw, b[i].rhw, "SetVertices rev rhw uniform");
        }
        for (int i = 0; i < 4; ++i) {
            a[i].z = b[i].z = 0.f;
            a[i].rhw = b[i].rhw = 0.f;
        }
        c.expectMem(a, b, sizeof a, what);
    };

    const RGBA cols[4] = {{255, 0, 0, 255}, {0, 255, 0, 128},
                          {0, 0, 255, 0}, {10, 20, 30, 40}};
    const float uvStd[8] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};
    const Rect rects[] = {
        {0, 0, 0, 0}, {0, 100, 200, 0}, {-50, -50, 50, 50},
        {200, 0, 0, 100}, // inverted
        {1e30f, 1e30f, -1e30f, -1e30f},
        {kDenorm, -0.f, -kDenorm, 0.f},
        {kInf, kNaN, -kInf, 1.f},
    };
    for (const Rect& rc : rects)
        runVerts(rc, cols, uvStd, "SetVertices rect edge");
    const float uvEdge[8] = {-1.f, 2.f, kNaN, kInf, 0.0009765625f,
                             1.0009765625f, -0.f, kDenorm};
    runVerts(Rect{10, 20, 110, 70}, cols, uvEdge, "SetVertices uv edge");
    for (int i = 0; i < 1000; ++i) {
        Rect rc{c.frand(-2000, 2000), c.frand(-2000, 2000),
                c.frand(-2000, 2000), c.frand(-2000, 2000)};
        RGBA cc[4];
        for (auto& col : cc)
            col = RGBA{(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                       (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        float uv[8];
        for (float& u : uv) u = c.frand(-2, 2);
        runVerts(rc, cc, uv, "SetVertices random");
    }

    const float rotEdge[][3] = {
        {0, 0, 0}, {1, 0, 0}, {0, 1, 1.5707963f}, {3, 4, 3.1415927f},
        {-5, -5, -2.5f}, {1e30f, -1e30f, 1e10f}, {kDenorm, 0, 100.f},
        {100, 200, 6.2831855f}, {1, 1, -6.2831855f},
    };
    for (auto& e : rotEdge) {
        Vec2 a = oR(e[0], e[1], e[2]), b = rR(e[0], e[1], e[2]);
        c.expectMem(&a, &b, sizeof(Vec2), "RotatePoint edge");
    }
    for (int i = 0; i < 2000; ++i) {
        float x = c.frand(-1000, 1000), y = c.frand(-1000, 1000);
        float ang = c.frand(-20, 20);
        Vec2 a = oR(x, y, ang), b = rR(x, y, ang);
        c.expectMem(&a, &b, sizeof(Vec2), "RotatePoint random");
    }
}

// ---- CRGBA ctor + CHudColours (alpha replace / pack = blend) --------
DT_TEST(hud_fx, hud_colours_rgba,
        "_ZN5CRGBAC1Ehhhh",
        "_ZN5CRGBAC2Ehhhh",
        "_ZN11CHudColoursC1Ev",
        "_ZN11CHudColoursC2Ev",
        "_ZN11CHudColoursD2Ev",
        "_ZN11CHudColours12SetRGBAValueEhhhhh",
        "_ZN11CHudColours7GetRGBAEh",
        "_ZN11CHudColours6GetRGBEhh",
        "_ZN11CHudColours12GetIntColourEh") {
    using RgbaCtorFn = void (*)(void*, uint8_t, uint8_t, uint8_t, uint8_t);
    using CtorFn = void (*)(void*);
    using SetFn = void (*)(void*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t);
    using GetRgbaFn = RGBA (*)(void*, uint8_t);
    using GetRgbFn = RGBA (*)(void*, uint8_t, uint8_t);
    using GetIntFn = uint32_t (*)(void*, uint8_t);
    RgbaCtorFn oC1, rC1, oC2, rC2;
    CtorFn oH1, rH1, oH2, rH2, oD, rD;
    SetFn oSet, rSet;
    GetRgbaFn oGetA, rGetA;
    GetRgbFn oGet, rGet;
    GetIntFn oInt, rInt;
    if (!c.pair("_ZN5CRGBAC1Ehhhh", oC1, rC1)) return;
    if (!c.pair("_ZN5CRGBAC2Ehhhh", oC2, rC2)) return;
    if (!c.pair("_ZN11CHudColoursC1Ev", oH1, rH1)) return;
    if (!c.pair("_ZN11CHudColoursC2Ev", oH2, rH2)) return;
    if (!c.pair("_ZN11CHudColoursD2Ev", oD, rD)) return;
    if (!c.pair("_ZN11CHudColours12SetRGBAValueEhhhhh", oSet, rSet)) return;
    if (!c.pair("_ZN11CHudColours7GetRGBAEh", oGetA, rGetA)) return;
    if (!c.pair("_ZN11CHudColours6GetRGBEhh", oGet, rGet)) return;
    if (!c.pair("_ZN11CHudColours12GetIntColourEh", oInt, rInt)) return;

    const uint8_t chanEdge[] = {0, 1, 127, 128, 254, 255};
    for (uint8_t r : chanEdge)
        for (uint8_t a : chanEdge) {
            unsigned char x[8], y[8], x2[8], y2[8];
            fillSentinel(x, 8); fillSentinel(y, 8);
            fillSentinel(x2, 8); fillSentinel(y2, 8);
            oC1(x, r, (uint8_t)(255 - r), a, (uint8_t)(r ^ a));
            rC1(y, r, (uint8_t)(255 - r), a, (uint8_t)(r ^ a));
            oC2(x2, a, r, (uint8_t)(r + a), 255);
            rC2(y2, a, r, (uint8_t)(r + a), 255);
            c.expectMem(x, y, 8, "CRGBA C1 edge");
            c.expectMem(x2, y2, 8, "CRGBA C2 edge");
        }
    for (int i = 0; i < 500; ++i) {
        unsigned char x[4], y[4];
        uint8_t v[4] = {(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                        (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        oC1(x, v[0], v[1], v[2], v[3]);
        rC1(y, v[0], v[1], v[2], v[3]);
        c.expectMem(x, y, 4, "CRGBA C1 random");
    }

    alignas(4) unsigned char ha[0x40], hb[0x40], ha2[0x40], hb2[0x40];
    fillSentinel(ha, sizeof ha); fillSentinel(hb, sizeof hb);
    fillSentinel(ha2, sizeof ha2); fillSentinel(hb2, sizeof hb2);
    oH1(ha); rH1(hb);
    oH2(ha2); rH2(hb2);
    c.expectMem(ha, hb, sizeof ha, "CHudColours C1 table");
    c.expectMem(ha2, hb2, sizeof ha2, "CHudColours C2 table");

    auto checkGetters = [&](const char* what) {
        for (int idx = 0; idx < 16; ++idx) {
            RGBA a = oGetA(ha, (uint8_t)idx), b = rGetA(hb, (uint8_t)idx);
            c.expectMem(&a, &b, 4, what);
            c.expectEq<uint32_t>(oInt(ha, (uint8_t)idx),
                                 rInt(hb, (uint8_t)idx), what);
            for (uint8_t alpha : chanEdge) {
                RGBA d = oGet(ha, (uint8_t)idx, alpha);
                RGBA e = rGet(hb, (uint8_t)idx, alpha);
                c.expectMem(&d, &e, 4, what);
            }
        }
    };
    checkGetters("CHudColours getters default table");
    for (int i = 0; i < 500; ++i) {
        uint8_t idx = (uint8_t)c.irand(0, 15);
        uint8_t v[4] = {(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                        (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        oSet(ha, idx, v[0], v[1], v[2], v[3]);
        rSet(hb, idx, v[0], v[1], v[2], v[3]);
        c.expectMem(ha, hb, sizeof ha, "CHudColours SetRGBAValue random");
        uint8_t alpha = (uint8_t)c.irand(0, 255);
        RGBA d = oGet(ha, idx, alpha), e = rGet(hb, idx, alpha);
        c.expectMem(&d, &e, 4, "CHudColours GetRGB random alpha");
        c.expectEq<uint32_t>(oInt(ha, idx), rInt(hb, idx),
                             "CHudColours GetIntColour random");
    }
    checkGetters("CHudColours getters mutated table");
    oD(ha); rD(hb); // D2: bare ret both sides, table must survive
    c.expectMem(ha, hb, sizeof ha, "CHudColours D2 leaves table");
}

// ---- CFont stateless measure / string helpers -----------------------
DT_TEST(hud_fx, font_stateless_helpers,
        "_ZN5CFont13ComputeHeightEf",
        "_ZN5CFont12GetNextSpaceEPt",
        "_ZN5CFont14character_codeEh",
        "_ZN5CFont28RemapCharacterWithoutGraphicEt",
        "_ZN5CFont20FindSubFontCharacterEth",
        "_ZN5CFont25FilterOutTokensFromStringEPt",
        "_ZN5CFont10ParseTokenEPtR5CRGBAhPc") {
    using HeightFn = float (*)(float);
    using NextSpaceFn = uint16_t* (*)(uint16_t*);
    using CharCodeFn = uint16_t (*)(uint8_t);
    using RemapFn = uint16_t (*)(uint16_t);
    using FindSubFn = uint16_t (*)(uint16_t, uint8_t);
    using FilterFn = void (*)(uint16_t*);
    using ParseFn = uint16_t* (*)(uint16_t*, RGBA*, uint8_t, char*);
    HeightFn oH, rH;
    NextSpaceFn oNS, rNS;
    CharCodeFn oCC, rCC;
    RemapFn oRM, rRM;
    FindSubFn oFS, rFS;
    FilterFn oFT, rFT;
    ParseFn oPT, rPT;
    if (!c.pair("_ZN5CFont13ComputeHeightEf", oH, rH)) return;
    if (!c.pair("_ZN5CFont12GetNextSpaceEPt", oNS, rNS)) return;
    if (!c.pair("_ZN5CFont14character_codeEh", oCC, rCC)) return;
    if (!c.pair("_ZN5CFont28RemapCharacterWithoutGraphicEt", oRM, rRM)) return;
    if (!c.pair("_ZN5CFont20FindSubFontCharacterEth", oFS, rFS)) return;
    if (!c.pair("_ZN5CFont25FilterOutTokensFromStringEPt", oFT, rFT)) return;
    if (!c.pair("_ZN5CFont10ParseTokenEPtR5CRGBAhPc", oPT, rPT)) return;

    const float scaleEdge[] = {0.f, -0.f, 1.f, 0.5f, -1.f, 2.5f,
                               1e30f, -1e30f, kDenorm, kInf, -kInf, kNaN};
    for (float s : scaleEdge)
        c.expectF32(oH(s), rH(s), "ComputeHeight edge");
    for (int i = 0; i < 1000; ++i) {
        float s = c.frand(-10, 10);
        c.expectF32(oH(s), rH(s), "ComputeHeight random");
    }

    for (int i = 0; i < 256; ++i)
        c.expectEq<uint16_t>(oCC((uint8_t)i), rCC((uint8_t)i),
                             "character_code sweep");
    for (int i = 0; i <= 0x140; ++i)
        c.expectEq<uint16_t>(oRM((uint16_t)i), rRM((uint16_t)i),
                             "RemapCharacterWithoutGraphic sweep");
    const uint8_t extraFonts[] = {0, 1, 2, 3, 255};
    for (uint8_t ef : extraFonts)
        for (int i = 0; i <= 0x110; ++i)
            c.expectEq<uint16_t>(oFS((uint16_t)i, ef), rFS((uint16_t)i, ef),
                                 "FindSubFontCharacter sweep");
    for (int i = 0; i < 2000; ++i) {
        uint16_t ch = (uint16_t)c.irand(0, 65535);
        uint8_t ef = (uint8_t)c.irand(0, 255);
        c.expectEq<uint16_t>(oFS(ch, ef), rFS(ch, ef),
                             "FindSubFontCharacter random");
        c.expectEq<uint16_t>(oRM(ch), rRM(ch),
                             "RemapCharacterWithoutGraphic random");
    }

    // GxtChar string builder; buffers padded with sentinel past NUL.
    auto toGxt = [](const char* s, uint16_t* out, size_t cap) {
        size_t i = 0;
        for (; s[i] && i + 1 < cap; ++i) out[i] = (uint8_t)s[i];
        out[i] = 0;
        for (size_t j = i + 1; j < cap; ++j) out[j] = 0xBEEF;
        return i;
    };
    const char* words[] = {
        "", "abc", "abc def", " abc", "a b c", "~r~abc def",
        "ab~longtoken~cd ef", "abc~r~", "~r~", "~h~word next",
        "word~r~more rest", "x", " ", "~n~line two",
    };
    for (const char* w : words) {
        uint16_t a[64], b[64];
        toGxt(w, a, 64);
        toGxt(w, b, 64);
        uint16_t* pa = oNS(a);
        uint16_t* pb = rNS(b);
        c.expectEq<long long>(pa - a, pb - b, "GetNextSpace edge offset");
        c.expectMem(a, b, sizeof a, "GetNextSpace leaves string");
    }
    { // non-ASCII stop char (>0x7F) in the ASCII scan path
        uint16_t a[64], b[64];
        toGxt("ab", a, 64); a[2] = 0x80; a[3] = 'c'; a[4] = 'd'; a[5] = 0;
        std::memcpy(b, a, sizeof a);
        c.expectEq<long long>(oNS(a) - a, rNS(b) - b,
                              "GetNextSpace non-ascii offset");
    }
    for (int i = 0; i < 500; ++i) {
        // Random word of safe chars + complete ~x~ tokens + a space.
        uint16_t a[64], b[64];
        int n = 0;
        int segs = c.irand(0, 5);
        for (int s = 0; s < segs && n < 40; ++s) {
            if (c.irand(0, 2) == 0) {
                a[n++] = '~';
                a[n++] = (uint16_t)('a' + c.irand(0, 25));
                a[n++] = '~';
            } else {
                int len = c.irand(1, 6);
                for (int k = 0; k < len; ++k)
                    a[n++] = (uint16_t)('a' + c.irand(0, 25));
            }
        }
        if (c.irand(0, 1)) { a[n++] = ' '; a[n++] = 'z'; }
        a[n] = 0;
        for (int j = n + 1; j < 64; ++j) a[j] = 0xBEEF;
        std::memcpy(b, a, sizeof a);
        c.expectEq<long long>(oNS(a) - a, rNS(b) - b,
                              "GetNextSpace random offset");
    }

    const char* tokenStrs[] = {
        "", "plain", "~r~red", "a~g~b~b~c", "~h~bright~n~next",
        "~longtoken~kept", "~~empty", "end~y~", "~r~~g~~b~",
    };
    for (const char* w : tokenStrs) {
        uint16_t a[64], b[64];
        toGxt(w, a, 64);
        toGxt(w, b, 64);
        oFT(a); rFT(b);
        c.expectMem(a, b, sizeof a, "FilterOutTokensFromString edge");
    }
    for (int i = 0; i < 500; ++i) {
        uint16_t a[128], b[128];
        int n = 0;
        int segs = c.irand(0, 8);
        for (int s = 0; s < segs && n < 90; ++s) {
            if (c.irand(0, 2) == 0) {
                a[n++] = '~';
                int len = c.irand(0, 4);
                for (int k = 0; k < len; ++k)
                    a[n++] = (uint16_t)('a' + c.irand(0, 25));
                a[n++] = '~';
            } else {
                int len = c.irand(1, 8);
                for (int k = 0; k < len; ++k) {
                    uint16_t ch = (uint16_t)c.irand(32, 126);
                    a[n++] = ch == '~' ? (uint16_t)'q' : ch;
                }
            }
        }
        a[n] = 0;
        for (int j = n + 1; j < 128; ++j) a[j] = 0xBEEF;
        std::memcpy(b, a, sizeof a);
        oFT(a); rFT(b);
        c.expectMem(a, b, sizeof a, "FilterOutTokensFromString random");
    }

    // ParseToken: ~h~ brighten with noColour=0 is pure colour math;
    // colour tokens are exercised with noColour=1 only, because
    // noColour=0 reads the per-side HudColour global table.
    struct ParseCase { const char* s; RGBA in; uint8_t noColour; bool nullTok; };
    const ParseCase parseCases[] = {
        {"~h~rest", {255, 255, 255, 200}, 0, false},
        {"~H~rest", {170, 171, 100, 255}, 0, false}, // 170*1.5=255 clamp edge
        {"~h~rest", {0, 1, 254, 0}, 0, false},
        {"~h~rest", {200, 200, 200, 77}, 1, false}, // noColour: unchanged
        {"~r~rest", {1, 2, 3, 4}, 1, false},
        {"~l~rest", {1, 2, 3, 4}, 1, false},
        {"~L~rest", {1, 2, 3, 4}, 0, false}, // uppercase L: no-op
        {"~n~rest", {1, 2, 3, 4}, 0, false},
        {"~<~rest", {1, 2, 3, 4}, 0, false},
        {"~z~rest", {9, 9, 9, 9}, 0, false}, // unknown token
        {"~abc~rest", {9, 9, 9, 9}, 0, false}, // multi-char: skipped
        {"~h~rest", {100, 150, 200, 50}, 0, true}, // tokenChar=nullptr
    };
    for (const ParseCase& pc : parseCases) {
        uint16_t a[64], b[64];
        toGxt(pc.s, a, 64);
        toGxt(pc.s, b, 64);
        RGBA ca = pc.in, cb = pc.in;
        char ta = 0x7F, tb = 0x7F;
        uint16_t* pa = oPT(a, &ca, pc.noColour, pc.nullTok ? nullptr : &ta);
        uint16_t* pb = rPT(b, &cb, pc.noColour, pc.nullTok ? nullptr : &tb);
        c.expectEq<long long>(pa - a, pb - b, "ParseToken edge offset");
        c.expectMem(&ca, &cb, 4, "ParseToken edge colour");
        c.expectEq<int>(ta, tb, "ParseToken edge tokenChar");
    }
    for (int i = 0; i < 1000; ++i) {
        uint16_t a[16], b[16];
        toGxt("~h~x", a, 16);
        toGxt("~h~x", b, 16);
        if (c.irand(0, 1)) a[1] = b[1] = 'H';
        RGBA ca{(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        RGBA cb = ca;
        char ta = 0, tb = 0;
        oPT(a, &ca, 0, &ta);
        rPT(b, &cb, 0, &tb);
        c.expectMem(&ca, &cb, 4, "ParseToken brighten random");
        c.expectEq<int>(ta, tb, "ParseToken brighten random tokenChar");
    }
}

// ---- FxSphere_c / FxPlane_c math ------------------------------------
DT_TEST(hud_fx, fx_sphere_plane,
        "_ZN10FxSphere_cC1Ev",
        "_ZN10FxSphere_cC2Ev",
        "_ZN10FxSphere_c11IsCollisionEPS_",
        "_ZN10FxSphere_c14GetDistToPlaneEP9FxPlane_c") {
    using CtorFn = void (*)(void*);
    using CollFn = uint8_t (*)(void*, void*);
    using DistFn = float (*)(void*, void*);
    CtorFn oC1, rC1, oC2, rC2;
    CollFn oCol, rCol;
    DistFn oDist, rDist;
    if (!c.pair("_ZN10FxSphere_cC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN10FxSphere_cC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN10FxSphere_c11IsCollisionEPS_", oCol, rCol)) return;
    if (!c.pair("_ZN10FxSphere_c14GetDistToPlaneEP9FxPlane_c", oDist, rDist)) return;

    // Ctor: compare radius (untouched) + lastPlaneRejected (zeroed);
    // centre excluded, see header note.
    for (int trial = 0; trial < 2; ++trial) {
        Sphere a, b;
        fillSentinel(&a, sizeof a);
        fillSentinel(&b, sizeof b);
        if (trial == 0) { oC1(&a); rC1(&b); } else { oC2(&a); rC2(&b); }
        c.expectEq<int32_t>(a.lastPlaneRejected, b.lastPlaneRejected,
                            "FxSphere ctor zeroes lastPlaneRejected");
        c.expectF32(a.radius, b.radius, "FxSphere ctor leaves radius");
    }

    auto runPair = [&](Sphere sa, Sphere sb, Plane pl, const char* what) {
        Sphere a1 = sa, a2 = sb, b1 = sa, b2 = sb;
        c.expectEq<int>(oCol(&a1, &a2), rCol(&b1, &b2), what);
        c.expectMem(&a1, &b1, sizeof(Sphere), what); // no mutation
        c.expectMem(&a2, &b2, sizeof(Sphere), what);
        c.expectF32(oDist(&a1, &pl), rDist(&b1, &pl), what);
        c.expectF32(oDist(&a2, &pl), rDist(&b2, &pl), what);
    };
    const Sphere sphEdge[][2] = {
        {{0, 0, 0, 1, 7}, {2, 0, 0, 1, -3}},      // exactly tangent: no hit
        {{0, 0, 0, 1, 0}, {1.999f, 0, 0, 1, 0}},  // just inside
        {{0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}},       // coincident points
        {{0, 0, 0, -2, 0}, {1, 0, 0, 1, 0}},      // negative radius
        {{kNaN, 0, 0, 1, 0}, {0, 0, 0, 1, 0}},    // NaN centre
        {{0, 0, 0, kNaN, 0}, {0, 0, 0, 1, 0}},    // NaN radius
        {{1e30f, 1e30f, 1e30f, 1e30f, 0}, {-1e30f, 0, 0, 1, 0}},
        {{0, 0, 0, kInf, 0}, {1e30f, 0, 0, 1, 0}},
    };
    const Plane planeEdge[] = {
        {1, 0, 0, 0}, {0, 1, 0, 5}, {0.5773503f, 0.5773503f, 0.5773503f, -2},
        {0, 0, 0, 3}, {kNaN, 1, 1, 1}, {2, -3, 0.5f, kInf},
    };
    for (auto& sp : sphEdge)
        for (const Plane& pl : planeEdge)
            runPair(sp[0], sp[1], pl, "FxSphere/FxPlane edge");
    for (int i = 0; i < 2000; ++i) {
        Sphere sa{c.frand(-100, 100), c.frand(-100, 100), c.frand(-100, 100),
                  c.frand(-10, 10), c.irand(-5, 5)};
        Sphere sb{c.frand(-100, 100), c.frand(-100, 100), c.frand(-100, 100),
                  c.frand(-10, 10), c.irand(-5, 5)};
        Plane pl{c.frand(-2, 2), c.frand(-2, 2), c.frand(-2, 2),
                 c.frand(-50, 50)};
        runPair(sa, sb, pl, "FxSphere/FxPlane random");
    }
}

// ---- Particle interpolation: FxInterpInfo*_c::GetVal ----------------
DT_TEST(hud_fx, fx_interp_getval,
        "_ZN19FxInterpInfoFloat_c6GetValEPff",
        "_ZN19FxInterpInfoFloat_c6GetValEiff",
        "_ZN18FxInterpInfoU255_c6GetValEPff",
        "_ZN16FxInterpInfo32_c6GetValEPff",
        "_ZN17FxInterpInfo255_c6GetValEPff") {
    using GetValFn = void (*)(void*, float*, float);
    using IntegralFn = float (*)(void*, int, float, float);
    GetValFn oF, rF, oU, rU, o32, r32, o255, r255;
    IntegralFn oI, rI;
    if (!c.pair("_ZN19FxInterpInfoFloat_c6GetValEPff", oF, rF)) return;
    if (!c.pair("_ZN19FxInterpInfoFloat_c6GetValEiff", oI, rI)) return;
    if (!c.pair("_ZN18FxInterpInfoU255_c6GetValEPff", oU, rU)) return;
    if (!c.pair("_ZN16FxInterpInfo32_c6GetValEPff", o32, r32)) return;
    if (!c.pair("_ZN17FxInterpInfo255_c6GetValEPff", o255, r255)) return;

    // One interp curve set: attribs<=4, keys<=6, times strictly
    // increasing from 0 (stored time*256). numKeys>=1 always: the
    // numKeys<=0 negative-index quirk is deliberately not exercised.
    auto runCurve = [&](auto* keyTag, GetValFn of, GetValFn rf,
                        const char* what) {
        using T = std::remove_pointer_t<decltype(keyTag)>;
        for (int iter = 0; iter < 400; ++iter) {
            const int attribs = iter == 0 ? 1 : c.irand(1, 4);
            const int keys = iter == 0 ? 1 : c.irand(1, 6);
            const uint8_t looped = (iter % 3 == 0) ? 1 : 0;
            uint16_t times[6];
            uint16_t t = 0;
            for (int k = 0; k < keys; ++k) {
                times[k] = t;
                t = (uint16_t)(t + c.irand(16, 512)); // +0.0625..2s
            }
            T store[4][6];
            T* ptrs[4];
            for (int a = 0; a < 4; ++a) {
                ptrs[a] = store[a];
                for (int k = 0; k < 6; ++k) {
                    if constexpr (std::is_floating_point_v<T>)
                        store[a][k] = c.frand(-100, 100);
                    else if constexpr (std::is_signed_v<T>)
                        store[a][k] = (T)c.irand(-30000, 30000);
                    else
                        store[a][k] = (T)c.irand(0, 65535);
                }
            }
            InterpObj oa, ob;
            oa.init(looped, (int8_t)keys, (int8_t)attribs, times, ptrs);
            ob.init(looped, (int8_t)keys, (int8_t)attribs, times, ptrs);
            const float last = times[keys - 1] / 256.f;
            const float probes[] = {-1.f, -0.f, 0.f, last * 0.5f, last,
                                    last + 0.001f, last * 3.7f, 1e30f,
                                    kInf, kNaN, c.frand(-1, last + 2)};
            // Probe index in the label so a rerun isolates which
            // probe class still diverges (0=-1 1=-0 2=0 3=last/2
            // 4=last 5=last+eps 6=last*3.7 7=1e30 8=inf 9=NaN
            // 10=random; looped when iter%3==0).
            for (int pi = 0; pi < 11; ++pi) {
                float va[8], vb[8];
                fillSentinel(va, sizeof va);
                fillSentinel(vb, sizeof vb);
                of(oa.buf, va, probes[pi]);
                rf(ob.buf, vb, probes[pi]);
                char label[96];
                std::snprintf(label, sizeof label, "%s probe%d%s",
                              what, pi, looped ? " looped" : "");
                c.expectMem(va, vb, sizeof va, label);
            }
            // Integral variant (Float only): keep time-delta >= 0 so
            // the key==0 m_times[-1] quirk path is not taken.
            if constexpr (std::is_floating_point_v<T>) {
                const float iprobes[][2] = {
                    {0.f, 0.f}, {last, last}, {last * 0.5f, last * 0.25f},
                    {last + 1.f, 0.5f}, {last * 2.f, last},
                    {c.frand(0, last + 1), 0.f},
                };
                for (auto& pr : iprobes) {
                    float time = pr[0];
                    float delta = pr[1] > time ? time : pr[1];
                    for (int a = 0; a < attribs; ++a)
                        c.expectF32(oI(oa.buf, a, time, delta),
                                    rI(ob.buf, a, time, delta),
                                    "FxInterpInfoFloat integral");
                }
            }
        }
    };
    runCurve((float*)nullptr, oF, rF, "FxInterpInfoFloat GetVal");
    runCurve((uint16_t*)nullptr, oU, rU, "FxInterpInfoU255 GetVal");
    runCurve((int16_t*)nullptr, o32, r32, "FxInterpInfo32 GetVal");
    runCurve((int16_t*)nullptr, o255, r255, "FxInterpInfo255 GetVal");
}

// ---- FxInfo*_c::GetValue on hand-built objects ----------------------
DT_TEST(hud_fx, fx_info_getvalue,
        "_ZN14FxInfoColour_c8GetValueEffffhPv",
        "_ZN12FxInfoSize_c8GetValueEffffhPv",
        "_ZN13FxInfoForce_c8GetValueEffffhPv",
        "_ZN13FxInfoFloat_c8GetValueEffffhPv") {
    using GetValueFn = void (*)(void*, float, float, float, float,
                                uint8_t, void*);
    GetValueFn oCol, rCol, oSize, rSize, oForce, rForce, oFloat, rFloat;
    if (!c.pair("_ZN14FxInfoColour_c8GetValueEffffhPv", oCol, rCol)) return;
    if (!c.pair("_ZN12FxInfoSize_c8GetValueEffffhPv", oSize, rSize)) return;
    if (!c.pair("_ZN13FxInfoForce_c8GetValueEffffhPv", oForce, rForce)) return;
    if (!c.pair("_ZN13FxInfoFloat_c8GetValueEffffhPv", oFloat, rFloat)) return;

    // Shared curve inputs per key type; attribs fixed per class
    // (Colour 4/U255, Size 4-or-2/32, Force 3/32).
    for (int iter = 0; iter < 400; ++iter) {
        const int keys = iter == 0 ? 1 : c.irand(1, 6);
        const uint8_t looped = (iter % 3 == 0) ? 1 : 0;
        const uint8_t timeMode = (uint8_t)(iter % 3); // 0, 1, other
        uint16_t times[6];
        uint16_t t = 0;
        for (int k = 0; k < keys; ++k) {
            times[k] = t;
            t = (uint16_t)(t + c.irand(16, 512));
        }
        const float last = times[keys - 1] / 256.f;
        // a=age, b=normalised, c=scale, d=life (names INFERENSI);
        // include d==0 (a/d inf/NaN) and out-of-range times.
        const float args[][4] = {
            {0, 0, 1, 1}, {last * 0.5f, 0.5f, 2, last + 1},
            {1, 0.25f, -3, 0}, {0, 0, 1, 0},
            {c.frand(0, 5), c.frand(-1, 2), c.frand(-5, 5), c.frand(0.1f, 5)},
            {1e30f, kNaN, 0, 1},
        };
        for (auto& ar : args) {
            const uint8_t flag = (uint8_t)c.irand(0, 255);

            { // FxInfoColour_c -> RenderInfo_t colour bytes at out+0
                uint16_t store[4][6];
                uint16_t* ptrs[4];
                for (int a = 0; a < 4; ++a) {
                    ptrs[a] = store[a];
                    for (int k = 0; k < 6; ++k)
                        store[a][k] = (uint16_t)c.irand(0, 65535);
                }
                FxInfoObj oa, ob;
                oa.init(timeMode, looped, (int8_t)keys, 4, times, ptrs);
                ob.init(timeMode, looped, (int8_t)keys, 4, times, ptrs);
                unsigned char outA[0xA4], outB[0xA4]; // RenderInfo_t
                fillSentinel(outA, sizeof outA);
                fillSentinel(outB, sizeof outB);
                oCol(oa.buf, ar[0], ar[1], ar[2], ar[3], flag, outA);
                rCol(ob.buf, ar[0], ar[1], ar[2], ar[3], flag, outB);
                c.expectMem(outA, outB, sizeof outA, "FxInfoColour GetValue");
            }
            { // FxInfoSize_c -> size/sizeBias at out+0x0C; attribs 4 or 2
                const int8_t attribs = (iter % 2 == 0) ? 4 : 2;
                int16_t store[4][6];
                int16_t* ptrs[4];
                for (int a = 0; a < 4; ++a) {
                    ptrs[a] = store[a];
                    for (int k = 0; k < 6; ++k)
                        store[a][k] = (int16_t)c.irand(-30000, 30000);
                }
                FxInfoObj oa, ob;
                oa.init(timeMode, looped, (int8_t)keys, attribs, times, ptrs);
                ob.init(timeMode, looped, (int8_t)keys, attribs, times, ptrs);
                unsigned char outA[0xA4], outB[0xA4];
                fillSentinel(outA, sizeof outA);
                fillSentinel(outB, sizeof outB);
                oSize(oa.buf, ar[0], ar[1], ar[2], ar[3], flag, outA);
                rSize(ob.buf, ar[0], ar[1], ar[2], ar[3], flag, outB);
                c.expectMem(outA, outB, sizeof outA, "FxInfoSize GetValue");
            }
            { // FxInfoForce_c -> vel += values*c at out+0x0C
                int16_t store[3][6];
                int16_t* ptrs[3];
                for (int a = 0; a < 3; ++a) {
                    ptrs[a] = store[a];
                    for (int k = 0; k < 6; ++k)
                        store[a][k] = (int16_t)c.irand(-30000, 30000);
                }
                FxInfoObj oa, ob;
                oa.init(timeMode, looped, (int8_t)keys, 3, times, ptrs);
                ob.init(timeMode, looped, (int8_t)keys, 3, times, ptrs);
                alignas(4) unsigned char outA[0x2C], outB[0x2C];
                for (int i = 0; i < 0x2C / 4; ++i) {
                    float v = c.frand(-10, 10);
                    std::memcpy(outA + i * 4, &v, 4);
                    std::memcpy(outB + i * 4, &v, 4);
                }
                oForce(oa.buf, ar[0], ar[1], ar[2], ar[3], flag, outA);
                rForce(ob.buf, ar[0], ar[1], ar[2], ar[3], flag, outB);
                c.expectMem(outA, outB, sizeof outA, "FxInfoForce GetValue");
            }
            { // FxInfoFloat_c -> hasFloatInfo byte at out+0x28 only
                FxInfoObj oa, ob;
                oa.init(timeMode, 0, 1, 0, times, nullptr);
                ob.init(timeMode, 0, 1, 0, times, nullptr);
                unsigned char outA[0x2C], outB[0x2C]; // MovementInfo_t
                fillSentinel(outA, sizeof outA);
                fillSentinel(outB, sizeof outB);
                oFloat(oa.buf, ar[0], ar[1], ar[2], ar[3], flag, outA);
                rFloat(ob.buf, ar[0], ar[1], ar[2], ar[3], flag, outB);
                c.expectMem(outA, outB, sizeof outA, "FxInfoFloat GetValue");
            }
        }
    }
}
