// Differential A/B expansion: HUD/FX/Weapons/Ped stateless helpers.
//
// Same rules as test_hud_fx.cpp: adapters call original + reversed
// with identical edge + random inputs, compare outputs/side effects
// bitwise (float near-miss tolerance in framework). Mangled names
// copied verbatim from ledger/functions-arm64.csv; only symbols
// actually called on both sides are listed in DT_TEST.
//
// State strategy: where a helper reads a per-side global table, the
// table is seeded identically on both sides through its exported
// data symbol (maVertices/NearScreenZ/RecipNearClip, ms_RadarTrace,
// aWeaponInfo, gCrossHair, CTimer ms, gaProjectileInfo,
// ms_apPedTypes/ms_apPedStats pointers, CGangs::Gang) and compared
// after the call. Rev global ctors are neutered while orig ctors
// run, so seeding first is what makes the two sides comparable.
// libc rand() is shared by both sides in-process: srand(seed) is
// called before EACH side wherever the callee consumes rand().
//
// Deliberately NOT tested here (reason):
// - Anything rendering / texture / Rw device: CSprite2d::Draw*,
//   DrawBarChart, CWeaponEffects::Init/Render, CRadar::Draw*,
//   CHud::Draw*, CFont::PrintString/GetStringWidth (font data).
// - CRadar::GetRadarTraceColour index <= 8: reads the HudColour
//   global, which has no definition in libdtrev (undefined symbol),
//   so the rev side cannot be seeded; only the index > 8 raw-return
//   quirk path is A/B-tested.
// - CRadar transforms through gTransformSin/Cos + menu/camera
//   globals (TransformRealWorldPointToRadarSpace etc.): sin/cos are
//   TU-static, not seedable; LimitRadarPoint/CalculateBlipAlpha
//   only rely on gMobileMenu menu-mode byte being 0 on both sides
//   in a fresh process (same assumption as test_hud_fx GetNextSpace).
// - List_c::RemoveTail on a sole item: dereferences nullptr in the
//   original (documented crash quirk), not exercised.
// - CMessages::CutString with a word longer than maxLength and no
//   space in the window: original scans before the buffer, rev
//   hard-cuts (documented deviation in Messages.cpp).
// - CMessages::InsertStringInString bytes past the first NUL:
//   original copies stack garbage there, rev zeroes (documented
//   deviation); comparison stops at the terminator.
// - FxInfo Noise/Jitter (rand + vel), Wind (g_fxMan wind pointers),
//   GroundCollide (ground query), AttractPt/AttractLine (entity
//   matrix), Flat (RwMatrixUpdate): need live FX/world state.
// - CWeapon::Fire*/Update/InitialiseWeapons etc.: entity/world/FX.
//   StopWeaponEffect with a live FxSystem (Kill) likewise; only
//   null-fx and type-18-no-kill paths are tested (original exempts
//   0x12 = molotov, not teargas 17; TERAMATI disasm).
// - CProjectileInfo::IsProjectileInRange remove=true with an
//   in-range projectile, RemoveAllProjectiles/RemoveProjectile:
//   delete real CProjectile objects from the world/pool.
// - CPedGroupMembership mutators (AddMember/SetLeader/AddFollower/
//   RemoveMember/Flush/Process/AppointNewLeader, copy ctor/From):
//   RegisterReference/CleanUpOldReference/decision-maker writes on
//   a real CPed; only ctor + read-only queries + the rand roll.
// - CPedStats/CPedType Initialise/Load/Shutdown: file IO
//   (PEDSTATS.DAT/PED.DAT) and delete[] of the seeded array.
// - CGangs::ChooseGangPedModel: zone/streaming state.
// - CExplosion::AddExplosion/Update: FX/audio/world state; the
//   slot array is TU-static, so getters are only exercised on the
//   zero/Initialise state reachable without AddExplosion.
#include "../framework.h"

#include <cstdlib>
#include <limits>

namespace {

const float kInf = std::numeric_limits<float>::infinity();
const float kNaN = std::numeric_limits<float>::quiet_NaN();
const float kDenorm = std::numeric_limits<float>::denorm_min();

struct RGBA {
    uint8_t r, g, b, a;
    ~RGBA() {}
};
static_assert(sizeof(RGBA) == 4, "CRGBA size");
struct Rect { float left, top, right, bottom; };
struct Vec2 { float x, y; };
struct Vec3 { float x, y, z; };
struct Vertex { float x, y, z, rhw; uint8_t r, g, b, a; float s, t; };
static_assert(sizeof(Vertex) == 0x1C, "RwOpenGLVertex size");

void fillSentinel(void* p, size_t n, unsigned char v = 0xA5) {
    std::memset(p, v, n);
}
// Deterministic non-trivial byte pattern, identical on both sides.
void fillPattern(void* p, size_t n, uint32_t seed = 0x1234567u) {
    auto* b = static_cast<unsigned char*>(p);
    uint32_t x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<unsigned char>(x >> 24);
    }
}
template <typename T>
void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T>
T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off, sizeof v);
    return v;
}
// Exported data symbol on both sides (seed/compare); failure recorded.
template <typename T>
bool pairData(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}
void toGxt(const char* s, uint16_t* out, size_t cap) {
    size_t i = 0;
    for (; s[i] && i + 1 < cap; ++i) out[i] = (uint8_t)s[i];
    out[i] = 0;
    for (size_t j = i + 1; j < cap; ++j) out[j] = 0xBEEF;
}

} // namespace

// ---- CSprite2d vertex-buffer writers (seeded maVertices) ------------
DT_TEST(hud2, sprite2d_vertex_writers,
        "_ZN9CSprite2dC1Ev", "_ZN9CSprite2dC2Ev",
        "_ZN9CSprite2dD1Ev", "_ZN9CSprite2dD2Ev",
        "_ZN9CSprite2d6DeleteEv",
        "_ZN9CSprite2d16SetRecipNearClipEv",
        "_ZN9CSprite2d19IsVertexBufferEmptyEv",
        "_ZN9CSprite2d18IsVertexBufferFullEv",
        "_ZN9CSprite2d11SetVerticesERK5CRectRK5CRGBAS5_S5_S5_",
        "_ZN9CSprite2d11SetVerticesERK5CRectRK5CRGBAS5_S5_S5_ffffffff",
        "_ZN9CSprite2d20SetVerticesForSniperERK5CRectRK5CRGBAS5_S5_S5_",
        "_ZN9CSprite2d11SetVerticesEffffffffRK5CRGBAS2_S2_S2_",
        "_ZN9CSprite2d11SetVerticesEiPfS0_RK5CRGBA",
        "_ZN9CSprite2d11SetVerticesEiPfP5CRGBA",
        "_ZN9CSprite2d15SetMaskVerticesEiPff",
        "_ZN9CSprite2d34OffsetTexCoordForBilinearFilteringEff") {
    using ThisFn = void (*)(void*);
    using BoolFn = bool (*)();
    using RectFn = void (*)(const Rect*, const RGBA*, const RGBA*,
                            const RGBA*, const RGBA*);
    using RectUvFn = void (*)(const Rect*, const RGBA*, const RGBA*,
                              const RGBA*, const RGBA*, float, float,
                              float, float, float, float, float, float);
    using CornersFn = void (*)(float, float, float, float, float, float,
                               float, float, const RGBA*, const RGBA*,
                               const RGBA*, const RGBA*);
    using NumUvFn = void (*)(int, float*, float*, const RGBA*);
    using NumColFn = void (*)(int, float*, RGBA*);
    using MaskFn = void (*)(int, float*, float);
    using OffsetFn = void (*)(float, float);
    ThisFn oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2, oDel, rDel, oRecip, rRecip;
    BoolFn oEmpty, rEmpty, oFull, rFull;
    RectFn oRect, rRect, oSniper, rSniper;
    RectUvFn oRectUv, rRectUv;
    CornersFn oCorners, rCorners;
    NumUvFn oNumUv, rNumUv;
    NumColFn oNumCol, rNumCol;
    MaskFn oMask, rMask;
    OffsetFn oOff, rOff;
    Vertex *oVerts, *rVerts;
    float *oNear, *rNear, *oRecipV, *rRecipV;
    int32_t *oNextV, *rNextV, *oNextI, *rNextI;
    if (!c.pair("_ZN9CSprite2dC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN9CSprite2dC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN9CSprite2dD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN9CSprite2dD2Ev", oD2, rD2)) return;
    if (!c.pair("_ZN9CSprite2d6DeleteEv", oDel, rDel)) return;
    if (!c.pair("_ZN9CSprite2d16SetRecipNearClipEv", oRecip, rRecip)) return;
    if (!c.pair("_ZN9CSprite2d19IsVertexBufferEmptyEv", oEmpty, rEmpty)) return;
    if (!c.pair("_ZN9CSprite2d18IsVertexBufferFullEv", oFull, rFull)) return;
    if (!c.pair("_ZN9CSprite2d11SetVerticesERK5CRectRK5CRGBAS5_S5_S5_", oRect, rRect)) return;
    if (!c.pair("_ZN9CSprite2d11SetVerticesERK5CRectRK5CRGBAS5_S5_S5_ffffffff", oRectUv, rRectUv)) return;
    if (!c.pair("_ZN9CSprite2d20SetVerticesForSniperERK5CRectRK5CRGBAS5_S5_S5_", oSniper, rSniper)) return;
    if (!c.pair("_ZN9CSprite2d11SetVerticesEffffffffRK5CRGBAS2_S2_S2_", oCorners, rCorners)) return;
    if (!c.pair("_ZN9CSprite2d11SetVerticesEiPfS0_RK5CRGBA", oNumUv, rNumUv)) return;
    if (!c.pair("_ZN9CSprite2d11SetVerticesEiPfP5CRGBA", oNumCol, rNumCol)) return;
    if (!c.pair("_ZN9CSprite2d15SetMaskVerticesEiPff", oMask, rMask)) return;
    if (!c.pair("_ZN9CSprite2d34OffsetTexCoordForBilinearFilteringEff", oOff, rOff)) return;
    if (!pairData(c, "_ZN9CSprite2d10maVerticesE", oVerts, rVerts)) return;
    if (!pairData(c, "_ZN9CSprite2d11NearScreenZE", oNear, rNear)) return;
    if (!pairData(c, "_ZN9CSprite2d13RecipNearClipE", oRecipV, rRecipV)) return;
    if (!pairData(c, "_ZN9CSprite2d16nextBufferVertexE", oNextV, rNextV)) return;
    if (!pairData(c, "_ZN9CSprite2d15nextBufferIndexE", oNextI, rNextI)) return;

    // ctor/dtor/Delete with null texture; SetRecipNearClip is empty.
    for (int trial = 0; trial < 2; ++trial) {
        alignas(8) unsigned char a[24], b[24];
        fillSentinel(a, sizeof a); fillSentinel(b, sizeof b);
        if (trial == 0) { oC1(a); rC1(b); } else { oC2(a); rC2(b); }
        c.expectMem(a, b, sizeof a, "CSprite2d ctor");
        oRecip(a); rRecip(b);
        c.expectMem(a, b, sizeof a, "CSprite2d SetRecipNearClip empty");
        oDel(a); rDel(b);
        c.expectMem(a, b, sizeof a, "CSprite2d Delete null texture");
        if (trial == 0) { oD1(a); rD1(b); } else { oD2(a); rD2(b); }
        c.expectMem(a, b, sizeof a, "CSprite2d dtor null texture");
    }
    const int32_t bufEdge[] = {-1, 0, 1, 0x7FC, 0x7FD, 0xFFA, 0xFFB, 100000};
    for (int32_t v : bufEdge)
        for (int32_t i : bufEdge) {
            *oNextV = *rNextV = v;
            *oNextI = *rNextI = i;
            c.expectEq<int>(oEmpty(), rEmpty(), "IsVertexBufferEmpty edge");
            c.expectEq<int>(oFull(), rFull(), "IsVertexBufferFull edge");
        }

    auto seed = [&](float nearZ, float recip) {
        fillPattern(oVerts, sizeof(Vertex) * 8, 0xABCDEFu);
        fillPattern(rVerts, sizeof(Vertex) * 8, 0xABCDEFu);
        *oNear = *rNear = nearZ;
        *oRecipV = *rRecipV = recip;
    };
    auto cmpVerts = [&](const char* what) {
        c.expectMem(oVerts, rVerts, sizeof(Vertex) * 8, what);
    };
    const RGBA cols[4] = {{255, 0, 0, 255}, {0, 255, 0, 128},
                          {0, 0, 255, 0}, {10, 20, 30, 40}};
    const Rect rects[] = {{0, 0, 0, 0}, {0, 100, 200, 0}, {-50, -50, 50, 50},
                          {200, 0, 0, 100}, {kInf, kNaN, -kInf, 1.f},
                          {kDenorm, -0.f, -kDenorm, 0.f}};
    const float nearEdge[] = {0.f, 1.f, -2.5f, kInf, kNaN, kDenorm};
    for (float nz : nearEdge)
        for (const Rect& rc : rects) {
            seed(nz, 0.25f);
            oRect(&rc, &cols[0], &cols[1], &cols[2], &cols[3]);
            rRect(&rc, &cols[0], &cols[1], &cols[2], &cols[3]);
            cmpVerts("SetVertices rect edge");
            seed(nz, -1.f);
            oSniper(&rc, &cols[0], &cols[1], &cols[2], &cols[3]);
            rSniper(&rc, &cols[0], &cols[1], &cols[2], &cols[3]);
            cmpVerts("SetVerticesForSniper edge");
        }
    for (int iter = 0; iter < 600; ++iter) {
        Rect rc{c.frand(-2000, 2000), c.frand(-2000, 2000),
                c.frand(-2000, 2000), c.frand(-2000, 2000)};
        RGBA cc[4];
        for (auto& col : cc)
            col = RGBA{(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                       (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        float uv[8];
        for (float& u : uv) u = c.frand(-2, 2);
        seed(c.frand(-10, 10), c.frand(-2, 2));
        oRectUv(&rc, &cc[0], &cc[1], &cc[2], &cc[3],
                uv[0], uv[1], uv[2], uv[3], uv[4], uv[5], uv[6], uv[7]);
        rRectUv(&rc, &cc[0], &cc[1], &cc[2], &cc[3],
                uv[0], uv[1], uv[2], uv[3], uv[4], uv[5], uv[6], uv[7]);
        cmpVerts("SetVertices rect+uv random");
        seed(c.frand(-10, 10), c.frand(-2, 2));
        float f[8];
        for (float& v : f) v = c.frand(-1000, 1000);
        oCorners(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7],
                 &cc[0], &cc[1], &cc[2], &cc[3]);
        rCorners(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7],
                 &cc[0], &cc[1], &cc[2], &cc[3]);
        cmpVerts("SetVertices corners random");
        // num-vertex overloads + mask, num in [-2, 8] (maVertices[8]).
        int num = c.irand(-2, 8);
        float screen[16], uvs[16];
        for (float& v : screen) v = c.frand(-500, 500);
        for (float& v : uvs) v = c.frand(-1, 2);
        seed(c.frand(-10, 10), c.frand(-2, 2));
        oNumUv(num, screen, uvs, &cc[0]);
        rNumUv(num, screen, uvs, &cc[0]);
        cmpVerts("SetVertices num/uv random");
        seed(c.frand(-10, 10), c.frand(-2, 2));
        RGBA many[8];
        for (auto& col : many)
            col = RGBA{(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                       (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        oNumCol(num, screen, many);
        rNumCol(num, screen, many);
        cmpVerts("SetVertices num/colours random");
        seed(c.frand(-10, 10), c.frand(-2, 2));
        float z = c.frand(-100, 100);
        oMask(num, screen, z);
        rMask(num, screen, z);
        cmpVerts("SetMaskVertices random");
        seed(0.f, 0.f);
        float w = iter % 7 == 0 ? 0.f : c.frand(-1000, 1000);
        float h = iter % 11 == 0 ? kInf : c.frand(-1000, 1000);
        oOff(w, h);
        rOff(w, h);
        cmpVerts("OffsetTexCoord random");
    }
}

// ---- CMessages GXT string helpers -----------------------------------
DT_TEST(hud2, messages_gxt_strings,
        "_ZN9CMessages18GetGxtStringLengthEPt",
        "_ZN9CMessages13GxtStringCopyEPtS0_t",
        "_ZN9CMessages16GxtStringCompareEPtS0_t",
        "_ZN9CMessages9CutStringEsPcPS0_",
        "_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_",
        "_ZN9CMessages20InsertStringInStringEPtS0_") {
    using LenFn = uint16_t (*)(uint16_t*);
    using CopyFn = void (*)(uint16_t*, uint16_t*, uint16_t);
    using CmpFn = uint8_t (*)(uint16_t*, uint16_t*, uint16_t);
    using CutFn = int16_t (*)(int16_t, char*, char**);
    using InsNumFn = void (*)(uint16_t*, int, int, int, int, int, int,
                              uint16_t*);
    using InsStrFn = void (*)(uint16_t*, uint16_t*);
    LenFn oLen, rLen;
    CopyFn oCopy, rCopy;
    CmpFn oCmp, rCmp;
    CutFn oCut, rCut;
    InsNumFn oInsN, rInsN;
    InsStrFn oInsS, rInsS;
    if (!c.pair("_ZN9CMessages18GetGxtStringLengthEPt", oLen, rLen)) return;
    if (!c.pair("_ZN9CMessages13GxtStringCopyEPtS0_t", oCopy, rCopy)) return;
    if (!c.pair("_ZN9CMessages16GxtStringCompareEPtS0_t", oCmp, rCmp)) return;
    if (!c.pair("_ZN9CMessages9CutStringEsPcPS0_", oCut, rCut)) return;
    if (!c.pair("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_", oInsN, rInsN)) return;
    if (!c.pair("_ZN9CMessages20InsertStringInStringEPtS0_", oInsS, rInsS)) return;

    const char* strs[] = {"", "a", "abc def", "~r~red ~1~ x", "hello world!"};
    for (const char* s : strs) {
        uint16_t a[64], b[64];
        toGxt(s, a, 64); toGxt(s, b, 64);
        c.expectEq<uint16_t>(oLen(a), rLen(b), "GetGxtStringLength edge");
        for (uint16_t len : {(uint16_t)0, (uint16_t)1, (uint16_t)2,
                             (uint16_t)5, (uint16_t)64, (uint16_t)0xFFFF}) {
            uint16_t da[64], db[64];
            fillSentinel(da, sizeof da); fillSentinel(db, sizeof db);
            // len 0xFFFF would overrun dst: only compare via len<=64
            // for the copy itself; 0xFFFF covered by compare below.
            if (len <= 64) {
                oCopy(da, a, len); rCopy(db, b, len);
                c.expectMem(da, db, sizeof da, "GxtStringCopy edge");
            }
            c.expectEq<int>(oCmp(a, b, len), rCmp(b, a, len),
                            "GxtStringCompare self edge");
        }
        uint16_t da[64], db[64];
        fillSentinel(da, sizeof da); fillSentinel(db, sizeof db);
        oCopy(da, nullptr, 8); rCopy(db, nullptr, 8);
        c.expectMem(da, db, sizeof da, "GxtStringCopy null src");
        oCopy(da, nullptr, 0); rCopy(db, nullptr, 0);
        c.expectMem(da, db, sizeof da, "GxtStringCopy null src len0");
    }
    for (int i = 0; i < 600; ++i) {
        uint16_t a[64], b[64], d[64];
        int n = c.irand(0, 40);
        for (int k = 0; k < n; ++k) a[k] = (uint16_t)c.irand(1, 0x2FF);
        a[n] = 0;
        for (int k = n + 1; k < 64; ++k) a[k] = 0xBEEF;
        std::memcpy(b, a, sizeof a);
        std::memcpy(d, a, sizeof a);
        if (n > 0 && c.irand(0, 1)) d[c.irand(0, n - 1)] ^= 0x55;
        c.expectEq<uint16_t>(oLen(a), rLen(b), "GetGxtStringLength random");
        uint16_t len = (uint16_t)c.irand(0, 70);
        c.expectEq<int>(oCmp(a, d, len), rCmp(b, d, len),
                        "GxtStringCompare random");
        uint16_t da[64], db[64];
        fillPattern(da, sizeof da); fillPattern(db, sizeof db);
        uint16_t clen = (uint16_t)c.irand(0, 64);
        oCopy(da, a, clen); rCopy(db, b, clen);
        c.expectMem(da, db, sizeof da, "GxtStringCopy random");
    }

    // CutString: maxLength >= longest word (see header note).
    const char* cutStrs[] = {"", "a", "hello world", "one two three four",
                             "aa bb cc dd ee ff gg hh ii jj",
                             "word  double  spaces here",
                             "trailing space ", " leading space here"};
    for (const char* s : cutStrs)
        // mx >= 8 = longest word ("trailing"); smaller mx is
        // the documented scan-before-buffer deviation (UB).
        for (int16_t mx : {(int16_t)8, (int16_t)11,
                           (int16_t)100, (int16_t)32767}) {
            char a[128], b[128];
            fillSentinel(a, sizeof a); fillSentinel(b, sizeof b);
            std::strcpy(a, s); std::strcpy(b, s);
            char *oa[32], *ob[32];
            fillSentinel(oa, sizeof oa); fillSentinel(ob, sizeof ob);
            int16_t ra = oCut(mx, a, oa), rb = rCut(mx, b, ob);
            c.expectEq<int>(ra, rb, "CutString edge count");
            c.expectMem(a, b, sizeof a, "CutString edge mutated");
            for (int k = 0; k < ra && k < 32; ++k)
                c.expectEq<long long>(oa[k] - a, ob[k] - b,
                                      "CutString edge offsets");
        }
    for (int i = 0; i < 400; ++i) {
        char a[256], b[256];
        int pos = 0, words = c.irand(1, 12);
        for (int w = 0; w < words; ++w) {
            int wl = c.irand(1, 6);
            for (int k = 0; k < wl; ++k) a[pos++] = (char)('a' + c.irand(0, 25));
            if (w + 1 < words) a[pos++] = ' ';
        }
        a[pos] = 0;
        std::memcpy(b, a, sizeof a);
        int16_t mx = (int16_t)c.irand(6, 40);
        char *oa[32], *ob[32];
        int16_t ra = oCut(mx, a, oa), rb = rCut(mx, b, ob);
        c.expectEq<int>(ra, rb, "CutString random count");
        c.expectMem(a, b, 256, "CutString random mutated");
        for (int k = 0; k < ra && k < 32; ++k)
            c.expectEq<long long>(oa[k] - a, ob[k] - b,
                                  "CutString random offsets");
    }

    const char* numStrs[] = {"", "plain", "~1~", "x~1~y~1~z",
                             "~1~~1~~1~~1~~1~~1~~1~~1~", "~2~ ~11~ ~~1~",
                             "end~1~", "~1"};
    const int numSets[][6] = {{0, 0, 0, 0, 0, 0},
                              {1, -2, 300, -4000, 50000, -600000},
                              {INT32_MIN, INT32_MAX, -1, 9, 10, 99}};
    for (const char* s : numStrs)
        for (auto& ns : numSets) {
            uint16_t src[64], da[256], db[256];
            toGxt(s, src, 64);
            fillSentinel(da, sizeof da); fillSentinel(db, sizeof db);
            oInsN(src, ns[0], ns[1], ns[2], ns[3], ns[4], ns[5], da);
            rInsN(src, ns[0], ns[1], ns[2], ns[3], ns[4], ns[5], db);
            c.expectMem(da, db, sizeof da, "InsertNumberInString edge");
        }
    {
        uint16_t da[64], db[64];
        fillSentinel(da, sizeof da); fillSentinel(db, sizeof db);
        oInsN(nullptr, 1, 2, 3, 4, 5, 6, da);
        rInsN(nullptr, 1, 2, 3, 4, 5, 6, db);
        c.expectMem(da, db, sizeof da, "InsertNumberInString null src");
    }
    for (int i = 0; i < 500; ++i) {
        uint16_t src[128], da[512], db[512];
        int n = 0, segs = c.irand(0, 8);
        for (int s = 0; s < segs && n < 90; ++s) {
            if (c.irand(0, 2) == 0) {
                src[n++] = '~'; src[n++] = '1'; src[n++] = '~';
            } else {
                int wl = c.irand(1, 8);
                for (int k = 0; k < wl; ++k)
                    src[n++] = (uint16_t)('a' + c.irand(0, 25));
            }
        }
        src[n] = 0;
        int ns[6];
        for (int& v : ns) v = c.irand(-1000000, 1000000);
        fillSentinel(da, sizeof da); fillSentinel(db, sizeof db);
        oInsN(src, ns[0], ns[1], ns[2], ns[3], ns[4], ns[5], da);
        rInsN(src, ns[0], ns[1], ns[2], ns[3], ns[4], ns[5], db);
        c.expectMem(da, db, sizeof da, "InsertNumberInString random");
    }

    // InsertStringInString: compare up to first NUL inclusive only.
    auto cmpVisible = [&](uint16_t* a, uint16_t* b, const char* what) {
        size_t i = 0;
        while (i < 400 && a[i] && a[i] == b[i]) ++i;
        c.check(i < 400 && a[i] == b[i], what);
    };
    const char* insCases[][2] = {{"", ""}, {"plain", "ins"}, {"~a~", "X"},
                                 {"a~a~b~a~c", "ZZ"}, {"~a~~a~", ""},
                                 {"no token here", "longer insert string"},
                                 {"~b~ ~a~", "mid"}};
    for (auto& cs : insCases) {
        uint16_t a[400], b[400], ins[64];
        toGxt(cs[0], a, 400); toGxt(cs[0], b, 400); toGxt(cs[1], ins, 64);
        oInsS(a, ins); rInsS(b, ins);
        cmpVisible(a, b, "InsertStringInString edge");
    }
    {
        uint16_t a[400], b[400];
        toGxt("~a~x", a, 400); toGxt("~a~x", b, 400);
        oInsS(a, nullptr); rInsS(b, nullptr);
        cmpVisible(a, b, "InsertStringInString null insert");
        oInsS(a, reinterpret_cast<uint16_t*>(-1));
        rInsS(b, reinterpret_cast<uint16_t*>(-1));
        cmpVisible(a, b, "InsertStringInString -1 insert");
        oInsS(nullptr, a); rInsS(nullptr, b); // no-op, must not crash
        c.check(true, "InsertStringInString null dst");
    }
    for (int i = 0; i < 400; ++i) {
        uint16_t a[400], b[400], ins[64];
        int n = 0, segs = c.irand(0, 6);
        for (int s = 0; s < segs && n < 60; ++s) {
            if (c.irand(0, 2) == 0) {
                a[n++] = '~'; a[n++] = 'a'; a[n++] = '~';
            } else {
                int wl = c.irand(1, 8);
                for (int k = 0; k < wl; ++k)
                    a[n++] = (uint16_t)('a' + c.irand(0, 25));
            }
        }
        a[n] = 0;
        for (int k = n + 1; k < 400; ++k) a[k] = 0xBEEF;
        std::memcpy(b, a, sizeof a);
        int m = c.irand(0, 20);
        for (int k = 0; k < m; ++k) ins[k] = (uint16_t)('A' + c.irand(0, 25));
        ins[m] = 0;
        oInsS(a, ins); rInsS(b, ins);
        cmpVisible(a, b, "InsertStringInString random");
    }
}

// ---- CRadar math + blip trace state (seeded ms_RadarTrace) ----------
DT_TEST(hud2, radar_math_blip_state,
        "_ZN6CRadar33TransformRealWorldToTexCoordSpaceER9CVector2DRKS0_ii",
        "_ZN6CRadar15LimitRadarPointER9CVector2D",
        "_ZN6CRadar18CalculateBlipAlphaEf",
        "_ZN6CRadar13ClipRadarPolyEP9CVector2DPKS0_",
        "_Z19ClipRadarTileCoordsRiS_",
        "_Z18IsPointInsideRadarRK9CVector2D",
        "_Z17GetTextureCornersiiP9CVector2D",
        "_Z21LineRadarBoxCollisionR9CVector2DRKS_S2_",
        "_Z25CopyToRadarTraceSerializeP20sRadarTraceSerializeR11sRadarTrace",
        "_Z27CopyFromRadarTraceSerializeP11sRadarTraceR20sRadarTraceSerialize",
        "_ZN6CRadar10InitialiseEv",
        "_ZN6CRadar15ClearActualBlipEi",
        "_ZN6CRadar21GetNewUniqueBlipIndexEi",
        "_ZN6CRadar23GetActualBlipArrayIndexEi",
        "_ZN6CRadar19GetRadarTraceColourEjhh",
        "_ZN6CRadar23HasThisBlipBeenRevealedEi",
        "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei",
        "_ZN6CRadar9ClearBlipEi",
        "_ZN6CRadar16ChangeBlipColourEij",
        "_ZN6CRadar20ChangeBlipBrightnessEii",
        "_ZN6CRadar15ChangeBlipScaleEii",
        "_ZN6CRadar17ChangeBlipDisplayEi12eBlipDisplay",
        "_ZN6CRadar13SetBlipSpriteEii",
        "_ZN6CRadar26SetBlipAlwaysDisplayInZoomEih",
        "_ZN6CRadar11SetBlipFadeEih",
        "_ZN6CRadar22SetCoordBlipAppearanceEih",
        "_ZN6CRadar15SetBlipFriendlyEih",
        "_ZN6CRadar16SetBlipEntryExitEiP10CEntryExit",
        "_ZN6CRadar14SetupRadarRectEii") {
    using TexFn = void (*)(Vec2*, const Vec2*, int, int);
    using LimitFn = float (*)(Vec2*);
    using AlphaFn = uint8_t (*)(float);
    using ClipPolyFn = int32_t (*)(Vec2*, const Vec2*);
    using ClipTileFn = bool (*)(int*, int*);
    using InsideFn = bool (*)(const Vec2*);
    using CornersFn = void (*)(int, int, Vec2*);
    using LineFn = int32_t (*)(Vec2*, const Vec2*, const Vec2*);
    using CopyToFn = void (*)(void*, void*);
    using CopyFromFn = void (*)(void*, void*);
    using VoidFn = void (*)();
    using IntFn = int32_t (*)(int);
    using ColourFn = uint32_t (*)(uint32_t, uint8_t, uint8_t);
    using RevealedFn = uint8_t (*)(int);
    using ClearEntFn = void (*)(int, int);
    using SetU32Fn = void (*)(int, uint32_t);
    using SetIntFn = void (*)(int, int);
    using SetU8Fn = void (*)(int, uint8_t);
    using SetPtrFn = void (*)(int, void*);
    using RectFn = void (*)(int, int);
    TexFn oTex, rTex; LimitFn oLim, rLim; AlphaFn oAlpha, rAlpha;
    ClipPolyFn oClip, rClip; ClipTileFn oTile, rTile;
    InsideFn oInside, rInside; CornersFn oCorners, rCorners;
    LineFn oLine, rLine; CopyToFn oCopyTo, rCopyTo;
    CopyFromFn oCopyFrom, rCopyFrom; VoidFn oInit, rInit;
    IntFn oClearActual, rClearActual, oNewIdx, rNewIdx, oActual, rActual,
        oClearBlip, rClearBlip;
    ColourFn oColour, rColour; RevealedFn oRevealed, rRevealed;
    ClearEntFn oClearEnt, rClearEnt;
    SetU32Fn oChColour, rChColour;
    SetIntFn oChBright, rChBright, oChScale, rChScale, oChDisp, rChDisp,
        oSprite, rSprite;
    SetU8Fn oZoom, rZoom, oFade, rFade, oAppear, rAppear, oFriend, rFriend;
    SetPtrFn oEntry, rEntry; RectFn oSetupRect, rSetupRect;
    unsigned char *oTrace, *rTrace;
    Rect *oRadarRect, *rRadarRect;
    float *oRange, *rRange;
    if (!c.pair("_ZN6CRadar33TransformRealWorldToTexCoordSpaceER9CVector2DRKS0_ii", oTex, rTex)) return;
    if (!c.pair("_ZN6CRadar15LimitRadarPointER9CVector2D", oLim, rLim)) return;
    if (!c.pair("_ZN6CRadar18CalculateBlipAlphaEf", oAlpha, rAlpha)) return;
    if (!c.pair("_ZN6CRadar13ClipRadarPolyEP9CVector2DPKS0_", oClip, rClip)) return;
    if (!c.pair("_Z19ClipRadarTileCoordsRiS_", oTile, rTile)) return;
    if (!c.pair("_Z18IsPointInsideRadarRK9CVector2D", oInside, rInside)) return;
    if (!c.pair("_Z17GetTextureCornersiiP9CVector2D", oCorners, rCorners)) return;
    if (!c.pair("_Z21LineRadarBoxCollisionR9CVector2DRKS_S2_", oLine, rLine)) return;
    if (!c.pair("_Z25CopyToRadarTraceSerializeP20sRadarTraceSerializeR11sRadarTrace", oCopyTo, rCopyTo)) return;
    if (!c.pair("_Z27CopyFromRadarTraceSerializeP11sRadarTraceR20sRadarTraceSerialize", oCopyFrom, rCopyFrom)) return;
    if (!c.pair("_ZN6CRadar10InitialiseEv", oInit, rInit)) return;
    // ClearActualBlip/ClearBlip return void; IntFn shape is ABI-safe.
    if (!c.pair("_ZN6CRadar15ClearActualBlipEi", oClearActual, rClearActual)) return;
    if (!c.pair("_ZN6CRadar21GetNewUniqueBlipIndexEi", oNewIdx, rNewIdx)) return;
    if (!c.pair("_ZN6CRadar23GetActualBlipArrayIndexEi", oActual, rActual)) return;
    if (!c.pair("_ZN6CRadar19GetRadarTraceColourEjhh", oColour, rColour)) return;
    if (!c.pair("_ZN6CRadar23HasThisBlipBeenRevealedEi", oRevealed, rRevealed)) return;
    if (!c.pair("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei", oClearEnt, rClearEnt)) return;
    if (!c.pair("_ZN6CRadar9ClearBlipEi", oClearBlip, rClearBlip)) return;
    if (!c.pair("_ZN6CRadar16ChangeBlipColourEij", oChColour, rChColour)) return;
    if (!c.pair("_ZN6CRadar20ChangeBlipBrightnessEii", oChBright, rChBright)) return;
    if (!c.pair("_ZN6CRadar15ChangeBlipScaleEii", oChScale, rChScale)) return;
    if (!c.pair("_ZN6CRadar17ChangeBlipDisplayEi12eBlipDisplay", oChDisp, rChDisp)) return;
    if (!c.pair("_ZN6CRadar13SetBlipSpriteEii", oSprite, rSprite)) return;
    if (!c.pair("_ZN6CRadar26SetBlipAlwaysDisplayInZoomEih", oZoom, rZoom)) return;
    if (!c.pair("_ZN6CRadar11SetBlipFadeEih", oFade, rFade)) return;
    if (!c.pair("_ZN6CRadar22SetCoordBlipAppearanceEih", oAppear, rAppear)) return;
    if (!c.pair("_ZN6CRadar15SetBlipFriendlyEih", oFriend, rFriend)) return;
    if (!c.pair("_ZN6CRadar16SetBlipEntryExitEiP10CEntryExit", oEntry, rEntry)) return;
    if (!c.pair("_ZN6CRadar14SetupRadarRectEii", oSetupRect, rSetupRect)) return;
    if (!pairData(c, "_ZN6CRadar13ms_RadarTraceE", oTrace, rTrace)) return;
    if (!pairData(c, "_ZN6CRadar11m_radarRectE", oRadarRect, rRadarRect)) return;
    if (!pairData(c, "_ZN6CRadar12m_radarRangeE", oRange, rRange)) return;

    const Vec2 pts[] = {{0, 0}, {1, 0}, {0.6f, 0.8f}, {3, 4}, {-2, -2},
                        {1, 1}, {-1, -1}, {kInf, 0}, {kNaN, 1},
                        {kDenorm, -kDenorm}, {1e30f, 1e30f}};
    for (const Vec2& p : pts) {
        Vec2 a = p, b = p;
        c.expectF32(oLim(&a), rLim(&b), "LimitRadarPoint edge");
        c.expectMem(&a, &b, sizeof(Vec2), "LimitRadarPoint edge point");
        c.expectEq<int>(oInside(&p), rInside(&p), "IsPointInsideRadar edge");
        for (int sx : {-1, 0, 6, 11, 12, 100})
            for (int sy : {-5, 0, 11, 12}) {
                Vec2 ta, tb;
                oTex(&ta, &p, sx, sy); rTex(&tb, &p, sx, sy);
                c.expectMem(&ta, &tb, sizeof(Vec2), "TexCoordSpace edge");
            }
    }
    const float distEdge[] = {-10.f, -0.f, 0.f, 1.f, 3.f, 5.9f, 6.f, 6.1f,
                              100.f, kInf, kNaN, kDenorm};
    for (float d : distEdge)
        c.expectEq<int>(oAlpha(d), rAlpha(d), "CalculateBlipAlpha edge");
    for (int i = 0; i < 2000; ++i) {
        Vec2 p{c.frand(-3, 3), c.frand(-3, 3)};
        Vec2 a = p, b = p;
        c.expectF32(oLim(&a), rLim(&b), "LimitRadarPoint random");
        c.expectMem(&a, &b, sizeof(Vec2), "LimitRadarPoint random point");
        c.expectEq<int>(oInside(&p), rInside(&p), "IsPointInsideRadar random");
    }
    for (int i = 0; i < 2000; ++i) {
        float d = c.frand(-2, 10);
        c.expectEq<int>(oAlpha(d), rAlpha(d), "CalculateBlipAlpha random");
        Vec2 p{c.frand(-4000, 4000), c.frand(-4000, 4000)};
        int sx = c.irand(-3, 15), sy = c.irand(-3, 15);
        Vec2 ta, tb;
        oTex(&ta, &p, sx, sy); rTex(&tb, &p, sx, sy);
        c.expectMem(&ta, &tb, sizeof(Vec2), "TexCoordSpace random");
        int xa = sx, ya = sy, xb = sx, yb = sy;
        c.expectEq<int>(oTile(&xa, &ya), rTile(&xb, &yb), "ClipRadarTileCoords random");
        c.expectEq<int>(xa, xb, "ClipRadarTileCoords x");
        c.expectEq<int>(ya, yb, "ClipRadarTileCoords y");
        Vec2 ca[5], cb[5];
        fillSentinel(ca, sizeof ca); fillSentinel(cb, sizeof cb);
        oCorners(sx, sy, ca); rCorners(sx, sy, cb);
        c.expectMem(ca, cb, sizeof ca, "GetTextureCorners random");
        Vec2 q{c.frand(-3, 3), c.frand(-3, 3)};
        Vec2 la, lb;
        fillSentinel(&la, sizeof la); fillSentinel(&lb, sizeof lb);
        c.expectEq<int>(oLine(&la, &p, &q), rLine(&lb, &p, &q),
                        "LineRadarBoxCollision random code");
        c.expectMem(&la, &lb, sizeof(Vec2), "LineRadarBoxCollision random out");
    }
    // ClipRadarPoly: quads inside / crossing / covering / outside.
    const Vec2 quads[][4] = {
        {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}},
        {{-2, -2}, {2, -2}, {2, 2}, {-2, 2}},
        {{2, 2}, {3, 2}, {3, 3}, {2, 3}},
        {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}},
        {{0, 0}, {2, 0}, {2, 2}, {0, 2}},
        {{-3, 0.5f}, {3, 0.5f}, {3, 1.5f}, {-3, 1.5f}},
        {{kNaN, 0}, {1, 0}, {1, 1}, {0, 1}},
        {{0, 0}, {0, 0}, {0, 0}, {0, 0}},
    };
    auto runQuad = [&](const Vec2 in[4], const char* what) {
        Vec2 oa[9], ob[9];
        fillSentinel(oa, sizeof oa); fillSentinel(ob, sizeof ob);
        int32_t ra = oClip(oa, in), rb = rClip(ob, in);
        c.expectEq<int>(ra, rb, what);
        c.expectMem(oa, ob, sizeof oa, what);
    };
    for (auto& q : quads) runQuad(q, "ClipRadarPoly edge");
    for (int i = 0; i < 1500; ++i) {
        Vec2 q[4];
        float cx = c.frand(-2, 2), cy = c.frand(-2, 2);
        float hw = c.frand(0, 3), hh = c.frand(0, 3);
        q[0] = {cx - hw, cy - hh}; q[1] = {cx + hw, cy - hh};
        q[2] = {cx + hw, cy + hh}; q[3] = {cx - hw, cy + hh};
        if (i % 3 == 0)
            for (auto& p : q) { p.x += c.frand(-1, 1); p.y += c.frand(-1, 1); }
        runQuad(q, "ClipRadarPoly random");
    }
    // Trace <-> serialize copies (pEntryExit as small fake handle).
    for (int i = 0; i < 300; ++i) {
        alignas(8) unsigned char trace[0x30], serA[0x28], serB[0x28];
        fillPattern(trace, sizeof trace, 0x777u + i);
        put<void*>(trace, 0x20, reinterpret_cast<void*>(
                                     (uintptr_t)c.irand(0, 0xFFFF)));
        fillPattern(serA, sizeof serA, 0x999u + i);
        std::memcpy(serB, serA, sizeof serA);
        oCopyTo(serA, trace); rCopyTo(serB, trace);
        c.expectMem(serA, serB, sizeof serA, "CopyToRadarTraceSerialize");
        alignas(8) unsigned char outA[0x30], outB[0x30];
        fillPattern(outA, sizeof outA, 0x555u + i);
        std::memcpy(outB, outA, sizeof outA);
        oCopyFrom(outA, serA); rCopyFrom(outB, serB);
        c.expectMem(outA, outB, sizeof outA, "CopyFromRadarTraceSerialize");
    }

    // Blip state: seed 250 traces identically, compare whole array.
    const size_t kTraceBytes = 250 * 0x30;
    auto seedTraces = [&]() {
        fillPattern(oTrace, kTraceBytes, 0xB11B5u);
        fillPattern(rTrace, kTraceBytes, 0xB11B5u);
        for (int i = 0; i < 250; ++i) {
            unsigned char* t = oTrace + i * 0x30;
            unsigned char* u = rTrace + i * 0x30;
            uint16_t ref = (uint16_t)(i + 1);
            if (i == 7) ref = 0xFFFE; // wrap edge for GetNewUniqueBlipIndex
            if (i == 8) ref = 0xFFFF;
            put<uint16_t>(t, 0x14, ref); put<uint16_t>(u, 0x14, ref);
            // flags @0x29: tracking on even, blipType = i%16, rest pattern
            uint16_t flags = (uint16_t)(((i % 16) << 10) |
                                        (i % 2 == 0 ? 0x0002 : 0) |
                                        (i * 37 & 0x3FF));
            t[0x29] = u[0x29] = (uint8_t)flags;
            t[0x2A] = u[0x2A] = (uint8_t)(flags >> 8);
            put<int32_t>(t, 0x04, i % 20); put<int32_t>(u, 0x04, i % 20);
            void* fake = reinterpret_cast<void*>((uintptr_t)(0x12340 + i * 0x40));
            put<void*>(t, 0x20, fake); put<void*>(u, 0x20, fake);
        }
    };
    auto cmpTraces = [&](const char* what) {
        c.expectMem(oTrace, rTrace, kTraceBytes, what);
    };
    auto refOf = [&](int idx) {
        return get<uint16_t>(oTrace + idx * 0x30, 0x14);
    };
    seedTraces();
    // GetRadarTraceColour raw-return path only (see header note).
    for (uint32_t idx : {9u, 10u, 100u, 0xFFFFFFFFu, 0x80000000u})
        for (uint8_t br : {(uint8_t)0, (uint8_t)1, (uint8_t)255})
            c.expectEq<uint32_t>(oColour(idx, br, 1), rColour(idx, br, 1),
                                 "GetRadarTraceColour index>8");
    for (int i = 0; i < 250; i += 17)
        c.expectEq<int>(oRevealed(i), rRevealed(i),
                        "HasThisBlipBeenRevealed (menu off)");
    for (int iter = 0; iter < 800; ++iter) {
        int idx = c.irand(0, 249);
        int id = idx | (refOf(idx) << 16);
        int op = c.irand(0, 15);
        switch (op) {
        case 0: c.expectEq<int>(oActual(id), rActual(id), "GetActualBlipArrayIndex"); break;
        case 1: c.expectEq<int>(oActual(id ^ 0x10000), rActual(id ^ 0x10000), "GetActualBlipArrayIndex wrong ref"); break;
        case 2: c.expectEq<int>(oNewIdx(idx), rNewIdx(idx), "GetNewUniqueBlipIndex"); break;
        case 3: { uint32_t v = (uint32_t)c.irand(0, INT32_MAX);
                   oChColour(id, v); rChColour(id, v); } break;
        case 4: { int v = c.irand(-2, 3); oChBright(id, v); rChBright(id, v); } break;
        case 5: { int v = c.irand(-100, 100); oChScale(id, v); rChScale(id, v); } break;
        case 6: { int v = c.irand(-5, 8); oChDisp(id, v); rChDisp(id, v); } break;
        case 7: { int v = c.irand(-200, 200); oSprite(id, v); rSprite(id, v); } break;
        case 8: { uint8_t v = (uint8_t)c.irand(0, 255); oZoom(id, v); rZoom(id, v); } break;
        case 9: { uint8_t v = (uint8_t)c.irand(0, 255); oFade(id, v); rFade(id, v); } break;
        case 10: { uint8_t v = (uint8_t)c.irand(0, 5); oAppear(id, v); rAppear(id, v); } break;
        case 11: { uint8_t v = (uint8_t)c.irand(0, 255); oFriend(id, v); rFriend(id, v); } break;
        case 12: {
            void* fake = reinterpret_cast<void*>((uintptr_t)c.irand(0, 0xFFFFF));
            oEntry(id, fake); rEntry(id, fake);
        } break;
        case 13: oClearBlip(id); rClearBlip(id); break;
        case 14: { int t = c.irand(0, 15), p = c.irand(0, 19);
                   oClearEnt(t, p); rClearEnt(t, p); } break;
        default: { int v = c.irand(-2, 252);
                   oClearActual(v); rClearActual(v); } break;
        }
        char label[64];
        std::snprintf(label, sizeof label,
                      "radar blip state random op%d", op);
        cmpTraces(label);
        // Reseed after a divergence so one bug does not
        // cascade into every later op check.
        if (std::memcmp(oTrace, rTrace, kTraceBytes) != 0)
            seedTraces();
    }
    c.expectEq<int>(oActual(-1), rActual(-1), "GetActualBlipArrayIndex -1");
    // SetupRadarRect + Initialise.
    for (int i = 0; i < 100; ++i) {
        int x = c.irand(-20, 30), y = c.irand(-20, 30);
        fillSentinel(oRadarRect, sizeof(Rect));
        fillSentinel(rRadarRect, sizeof(Rect));
        oSetupRect(x, y); rSetupRect(x, y);
        c.expectMem(oRadarRect, rRadarRect, sizeof(Rect), "SetupRadarRect");
    }
    seedTraces();
    *oRange = *rRange = -123.f;
    oInit(); rInit();
    cmpTraces("CRadar::Initialise traces");
    c.expectF32(*oRange, *rRange, "CRadar::Initialise range");
}

// ---- CWidget geometry / gradient / field helpers --------------------
DT_TEST(hud2, widget_geometry_fields,
        "_ZN7CWidget12IsInsideRectE9CVector2D5CRect",
        "_ZN7CWidget14IsInsideCircleE9CVector2D5CRect",
        "_ZN7CWidget16GetGradientColorEfi",
        "_ZN7CWidget10GetEnabledEv",
        "_ZN7CWidget10SetEnabledEb",
        "_ZN7CWidget15ClearTapHistoryEv",
        "_ZN7CWidget19DecrementFrameCountEv",
        "_ZN7CWidget14GetWidgetValueEv",
        "_ZN7CWidget14SetWidgetValueEf",
        "_ZN7CWidget8IsButtonEv",
        "_ZN7CWidget10IsHeldDownEv",
        "_ZN7CWidget8IsRegionEv",
        "_ZN7CWidget15GetWidgetValue2EPfS0_",
        "_ZN7CWidget15SetWidgetValue2Eff",
        "_ZN7CWidget15SetWidgetValue3Efff") {
    using InsideFn = bool (*)(void*, Vec2, Rect);
    using GradFn = RGBA (*)(void*, float, int);
    using BoolThisFn = bool (*)(void*);
    using VoidThisFn = void (*)(void*);
    using SetBoolFn = void (*)(void*, bool);
    using GetValFn = float (*)(void*);
    using SetValFn = void (*)(void*, float);
    using GetVal2Fn = void (*)(void*, float*, float*);
    using SetVal2Fn = void (*)(void*, float, float);
    using SetVal3Fn = void (*)(void*, float, float, float);
    InsideFn oInRect, rInRect, oInCirc, rInCirc;
    GradFn oGrad, rGrad;
    BoolThisFn oGetEn, rGetEn, oIsBtn, rIsBtn, oIsHeld, rIsHeld,
        oIsRegion, rIsRegion;
    VoidThisFn oClearTap, rClearTap, oDecFrame, rDecFrame;
    SetBoolFn oSetEn, rSetEn;
    GetValFn oGetVal, rGetVal;
    SetValFn oSetVal, rSetVal;
    GetVal2Fn oGetVal2, rGetVal2;
    SetVal2Fn oSetVal2, rSetVal2;
    SetVal3Fn oSetVal3, rSetVal3;
    if (!c.pair("_ZN7CWidget12IsInsideRectE9CVector2D5CRect", oInRect, rInRect)) return;
    if (!c.pair("_ZN7CWidget14IsInsideCircleE9CVector2D5CRect", oInCirc, rInCirc)) return;
    if (!c.pair("_ZN7CWidget16GetGradientColorEfi", oGrad, rGrad)) return;
    if (!c.pair("_ZN7CWidget10GetEnabledEv", oGetEn, rGetEn)) return;
    if (!c.pair("_ZN7CWidget10SetEnabledEb", oSetEn, rSetEn)) return;
    if (!c.pair("_ZN7CWidget15ClearTapHistoryEv", oClearTap, rClearTap)) return;
    if (!c.pair("_ZN7CWidget19DecrementFrameCountEv", oDecFrame, rDecFrame)) return;
    if (!c.pair("_ZN7CWidget14GetWidgetValueEv", oGetVal, rGetVal)) return;
    if (!c.pair("_ZN7CWidget14SetWidgetValueEf", oSetVal, rSetVal)) return;
    if (!c.pair("_ZN7CWidget8IsButtonEv", oIsBtn, rIsBtn)) return;
    if (!c.pair("_ZN7CWidget10IsHeldDownEv", oIsHeld, rIsHeld)) return;
    if (!c.pair("_ZN7CWidget8IsRegionEv", oIsRegion, rIsRegion)) return;
    if (!c.pair("_ZN7CWidget15GetWidgetValue2EPfS0_", oGetVal2, rGetVal2)) return;
    if (!c.pair("_ZN7CWidget15SetWidgetValue2Eff", oSetVal2, rSetVal2)) return;
    if (!c.pair("_ZN7CWidget15SetWidgetValue3Efff", oSetVal3, rSetVal3)) return;

    alignas(8) unsigned char wa[0xA8], wb[0xA8]; // CWidget size
    auto seed = [&]() {
        fillPattern(wa, sizeof wa, 0x1234ABCDu);
        fillPattern(wb, sizeof wb, 0x1234ABCDu);
    };
    seed();
    c.expectEq<int>(oIsBtn(wa), rIsBtn(wb), "CWidget::IsButton");
    c.expectEq<int>(oIsHeld(wa), rIsHeld(wb), "CWidget::IsHeldDown");
    c.expectEq<int>(oIsRegion(wa), rIsRegion(wb), "CWidget::IsRegion");
    float oa = 123.5f, ob = 123.5f, oc = -7.f, od = -7.f;
    oGetVal2(wa, &oa, &oc); rGetVal2(wb, &ob, &od);
    c.expectF32(oa, ob, "GetWidgetValue2 untouched x");
    c.expectF32(oc, od, "GetWidgetValue2 untouched y");
    oSetVal2(wa, 1.f, 2.f); rSetVal2(wb, 1.f, 2.f);
    oSetVal3(wa, 1.f, 2.f, 3.f); rSetVal3(wb, 1.f, 2.f, 3.f);
    c.expectMem(wa, wb, sizeof wa, "SetWidgetValue2/3 no-op");

    const Rect rects[] = {{0, 100, 200, 0}, {-50, 50, 50, -50},
                          {200, 0, 0, 100}, {0, 0, 0, 0},
                          {kNaN, 1, 1, 0}, {-1e30f, 1e30f, 1e30f, -1e30f}};
    const Vec2 pts[] = {{0, 0}, {100, 50}, {200, 50}, {0, 50}, {100, 100},
                        {100, 0}, {-50, 0}, {50, 0}, {kNaN, 0}, {kInf, 0}};
    for (int ri = 0; ri < 6; ++ri)
        for (int pi = 0; pi < 10; ++pi) {
            char label[64];
            std::snprintf(label, sizeof label,
                          "IsInsideRect edge r%d p%d", ri, pi);
            c.expectEq<int>(oInRect(wa, pts[pi], rects[ri]),
                            rInRect(wb, pts[pi], rects[ri]), label);
            std::snprintf(label, sizeof label,
                          "IsInsideCircle edge r%d p%d", ri, pi);
            c.expectEq<int>(oInCirc(wa, pts[pi], rects[ri]),
                            rInCirc(wb, pts[pi], rects[ri]), label);
        }
    const float gradEdge[] = {-2.f, -0.5f, -0.f, 0.f, 0.25f, 0.5f, 0.75f,
                              1.f, 1.5f, 2.f, 100.f, kInf, -kInf, kNaN,
                              kDenorm};
    for (float v : gradEdge)
        for (int alpha : {-1, 0, 1, 127, 255, 256, 100000}) {
            RGBA a = oGrad(wa, v, alpha), b = rGrad(wb, v, alpha);
            c.expectMem(&a, &b, 4, "GetGradientColor edge");
        }
    for (int i = 0; i < 1500; ++i) {
        Rect rc{c.frand(-500, 500), c.frand(-500, 500),
                c.frand(-500, 500), c.frand(-500, 500)};
        Vec2 p{c.frand(-600, 600), c.frand(-600, 600)};
        c.expectEq<int>(oInRect(wa, p, rc), rInRect(wb, p, rc),
                        "IsInsideRect random");
        c.expectEq<int>(oInCirc(wa, p, rc), rInCirc(wb, p, rc),
                        "IsInsideCircle random");
    }
    for (int i = 0; i < 1500; ++i) {
        float v = c.frand(-1, 2);
        int alpha = c.irand(-300, 600);
        RGBA a = oGrad(wa, v, alpha), b = rGrad(wb, v, alpha);
        c.expectMem(&a, &b, 4, "GetGradientColor random");
    }
    // Field helpers on the seeded object (m_bEnabled 0x59,
    // m_fTapHistory 0x5C, m_nFrameCount 0x88, m_fUserData 0x90).
    for (int i = 0; i < 500; ++i) {
        seed();
        bool en = c.irand(0, 1) != 0;
        oSetEn(wa, en); rSetEn(wb, en);
        c.expectEq<int>(oGetEn(wa), rGetEn(wb), "GetEnabled random");
        oClearTap(wa); rClearTap(wb);
        int32_t frames = c.irand(-5, 1000);
        put<int32_t>(wa, 0x88, frames); put<int32_t>(wb, 0x88, frames);
        oDecFrame(wa); rDecFrame(wb);
        float val = c.frand(-1000, 1000);
        oSetVal(wa, val); rSetVal(wb, val);
        c.expectF32(oGetVal(wa), rGetVal(wb), "GetWidgetValue random");
        c.expectMem(wa, wb, sizeof wa, "CWidget field helpers random");
    }
    for (int32_t frames : {-100, -2, -1, 0, 1, 2, INT32_MAX}) {
        seed();
        put<int32_t>(wa, 0x88, frames); put<int32_t>(wb, 0x88, frames);
        // DecrementFrameCount also clears m_bEnabled at 0.
        wa[0x59] = wb[0x59] = 1;
        oDecFrame(wa); rDecFrame(wb);
        c.expectMem(wa, wb, sizeof wa, "DecrementFrameCount edge");
    }
}

// ---- List_c / ListItem_c (FX intrusive list) ------------------------
DT_TEST(hud2, fx_list_ops,
        "_ZN10ListItem_cC1Ev", "_ZN10ListItem_cC2Ev",
        "_ZN10ListItem_cD1Ev", "_ZN10ListItem_cD2Ev",
        "_ZN6List_cC1Ev", "_ZN6List_cC2Ev",
        "_ZN6List_cD1Ev", "_ZN6List_cD2Ev",
        "_ZN6List_c7AddItemEP10ListItem_c",
        "_ZN6List_c10RemoveItemEP10ListItem_c",
        "_ZN6List_c10RemoveHeadEv",
        "_ZN6List_c9RemoveAllEv",
        "_ZN6List_c11GetNumItemsEv",
        "_ZN6List_c10AppendItemEP10ListItem_c",
        "_ZN6List_c15InsertAfterItemEP10ListItem_cS1_",
        "_ZN6List_c16InsertBeforeItemEP10ListItem_cS1_",
        "_ZN6List_c10RemoveTailEv",
        "_ZN6List_c7GetTailEv",
        "_ZN6List_c7GetPrevEP10ListItem_c",
        "_ZN6List_c13GetItemOffsetEhi") {
    using CtorFn = void (*)(void*);
    using AddFn = int32_t (*)(void*, void*);
    using InsertFn = int32_t (*)(void*, void*, void*);
    using PopFn = void* (*)(void*);
    using CountFn = int32_t (*)(void*);
    using PrevFn = void* (*)(void*, void*);
    using OffsetFn = void* (*)(void*, uint8_t, int32_t);
    CtorFn oItemC1, rItemC1, oItemC2, rItemC2, oItemD1, rItemD1,
        oItemD2, rItemD2, oListC1, rListC1, oListC2, rListC2,
        oListD1, rListD1, oListD2, rListD2;
    AddFn oAdd, rAdd, oRemove, rRemove, oAppend, rAppend;
    InsertFn oInsAfter, rInsAfter, oInsBefore, rInsBefore;
    PopFn oRemHead, rRemHead, oRemTail, rRemTail, oTail, rTail;
    CountFn oRemoveAll, rRemoveAll, oCount, rCount;
    PrevFn oPrev, rPrev;
    OffsetFn oOffset, rOffset;
    if (!c.pair("_ZN10ListItem_cC1Ev", oItemC1, rItemC1)) return;
    if (!c.pair("_ZN10ListItem_cC2Ev", oItemC2, rItemC2)) return;
    if (!c.pair("_ZN10ListItem_cD1Ev", oItemD1, rItemD1)) return;
    if (!c.pair("_ZN10ListItem_cD2Ev", oItemD2, rItemD2)) return;
    if (!c.pair("_ZN6List_cC1Ev", oListC1, rListC1)) return;
    if (!c.pair("_ZN6List_cC2Ev", oListC2, rListC2)) return;
    if (!c.pair("_ZN6List_cD1Ev", oListD1, rListD1)) return;
    if (!c.pair("_ZN6List_cD2Ev", oListD2, rListD2)) return;
    if (!c.pair("_ZN6List_c7AddItemEP10ListItem_c", oAdd, rAdd)) return;
    if (!c.pair("_ZN6List_c10RemoveItemEP10ListItem_c", oRemove, rRemove)) return;
    if (!c.pair("_ZN6List_c10RemoveHeadEv", oRemHead, rRemHead)) return;
    if (!c.pair("_ZN6List_c9RemoveAllEv", oRemoveAll, rRemoveAll)) return;
    if (!c.pair("_ZN6List_c11GetNumItemsEv", oCount, rCount)) return;
    if (!c.pair("_ZN6List_c10AppendItemEP10ListItem_c", oAppend, rAppend)) return;
    if (!c.pair("_ZN6List_c15InsertAfterItemEP10ListItem_cS1_", oInsAfter, rInsAfter)) return;
    if (!c.pair("_ZN6List_c16InsertBeforeItemEP10ListItem_cS1_", oInsBefore, rInsBefore)) return;
    if (!c.pair("_ZN6List_c10RemoveTailEv", oRemTail, rRemTail)) return;
    if (!c.pair("_ZN6List_c7GetTailEv", oTail, rTail)) return;
    if (!c.pair("_ZN6List_c7GetPrevEP10ListItem_c", oPrev, rPrev)) return;
    if (!c.pair("_ZN6List_c13GetItemOffsetEhi", oOffset, rOffset)) return;

    // Item layout 0x10 {prev,next}; list 0x18 {head,tail,count,pad}.
    struct Node { void* prev; void* next; };
    struct List { void* head; void* tail; int32_t count; int32_t pad; };
    static_assert(sizeof(Node) == 0x10 && sizeof(List) == 0x18, "list layout");
    for (int trial = 0; trial < 2; ++trial) {
        Node na, nb;
        fillSentinel(&na, sizeof na); fillSentinel(&nb, sizeof nb);
        if (trial == 0) { oItemC1(&na); rItemC1(&nb); }
        else { oItemC2(&na); rItemC2(&nb); }
        c.expectMem(&na, &nb, sizeof na, "ListItem ctor");
        if (trial == 0) { oItemD1(&na); rItemD1(&nb); }
        else { oItemD2(&na); rItemD2(&nb); }
        c.expectMem(&na, &nb, sizeof na, "ListItem dtor leaves links");
        List la, lb;
        fillSentinel(&la, sizeof la); fillSentinel(&lb, sizeof lb);
        if (trial == 0) { oListC1(&la); rListC1(&lb); }
        else { oListC2(&la); rListC2(&lb); }
        // head/tail/count compared; tail padding stays sentinel.
        c.expectMem(&la, &lb, sizeof la, "List ctor");
        if (trial == 0) { oListD1(&la); rListD1(&lb); }
        else { oListD2(&la); rListD2(&lb); }
        c.expectMem(&la, &lb, sizeof la, "List dtor leaves state");
    }

    constexpr int kNodes = 16;
    Node nodesA[kNodes], nodesB[kNodes];
    List la, lb;
    auto idxOf = [&](Node* base, void* p) -> int {
        if (!p) return -1;
        return (int)(static_cast<Node*>(p) - base);
    };
    // Model: order of node indices + expected count (insert-not-found
    // quirk makes count diverge from order size).
    int order[kNodes];
    int orderLen = 0;
    int expectCount = 0;
    bool inList[kNodes] = {};
    auto reset = [&]() {
        fillSentinel(&la, sizeof la); fillSentinel(&lb, sizeof lb);
        oListC1(&la); rListC1(&lb);
        for (int i = 0; i < kNodes; ++i) {
            oItemC1(&nodesA[i]); rItemC1(&nodesB[i]);
            inList[i] = false;
        }
        orderLen = 0;
        expectCount = 0;
    };
    auto verify = [&](const char* what) {
        c.expectEq<int>(oCount(&la), rCount(&lb), what);
        c.expectEq<int>(oCount(&la), expectCount, what);
        c.expectEq<int>(idxOf(nodesA, la.head), idxOf(nodesB, lb.head), what);
        c.expectEq<int>(idxOf(nodesA, la.tail), idxOf(nodesB, lb.tail), what);
        c.expectEq<int>(idxOf(nodesA, oTail(&la)),
                        idxOf(nodesB, rTail(&lb)), what);
        // Walk both lists, compare index sequence + prev links.
        Node* pa = static_cast<Node*>(la.head);
        Node* pb = static_cast<Node*>(lb.head);
        int steps = 0;
        while (pa && pb && steps <= kNodes) {
            c.expectEq<int>(idxOf(nodesA, pa), idxOf(nodesB, pb), what);
            c.expectEq<int>(idxOf(nodesA, pa->prev),
                            idxOf(nodesB, pb->prev), what);
            if (steps < orderLen)
                c.expectEq<int>(idxOf(nodesA, pa), order[steps], what);
            pa = static_cast<Node*>(pa->next);
            pb = static_cast<Node*>(pb->next);
            ++steps;
        }
        c.expectEq<int>(steps, orderLen, what);
        c.check(pa == nullptr && pb == nullptr, what);
        for (int off = -2; off <= orderLen + 2; ++off)
            for (uint8_t fromHead : {(uint8_t)0, (uint8_t)1, (uint8_t)255}) {
                c.expectEq<int>(idxOf(nodesA, oOffset(&la, fromHead, off)),
                                idxOf(nodesB, rOffset(&lb, fromHead, off)),
                                "GetItemOffset");
            }
    };
    auto freeNode = [&]() -> int {
        for (int i = 0; i < kNodes; ++i)
            if (!inList[i]) return i;
        return -1;
    };
    auto modelInsertAt = [&](int pos, int node) {
        for (int i = orderLen; i > pos; --i) order[i] = order[i - 1];
        order[pos] = node;
        ++orderLen;
        inList[node] = true;
    };
    auto modelRemoveAt = [&](int pos) {
        inList[order[pos]] = false;
        for (int i = pos; i + 1 < orderLen; ++i) order[i] = order[i + 1];
        --orderLen;
    };

    reset();
    verify("List empty");
    c.expectEq<long long>((long long)(uintptr_t)oRemHead(&la),
                          (long long)(uintptr_t)rRemHead(&lb),
                          "RemoveHead empty");
    c.expectEq<long long>((long long)(uintptr_t)oRemTail(&la),
                          (long long)(uintptr_t)rRemTail(&lb),
                          "RemoveTail empty");
    verify("List empty after pops");

    for (int iter = 0; iter < 3000; ++iter) {
        int op = c.irand(0, 9);
        int node = freeNode();
        if ((op <= 3 && node < 0) || (op >= 4 && op <= 7 && orderLen == 0))
            op = 8;
        switch (op) {
        case 0: { // prepend
            c.expectEq<int>(oAdd(&la, &nodesA[node]),
                            rAdd(&lb, &nodesB[node]), "AddItem ret");
            modelInsertAt(0, node); ++expectCount;
            break;
        }
        case 1: { // append
            c.expectEq<int>(oAppend(&la, &nodesA[node]),
                            rAppend(&lb, &nodesB[node]), "AppendItem ret");
            modelInsertAt(orderLen, node); ++expectCount;
            break;
        }
        case 2: case 3: { // insert after/before member or absent target
            bool absent = orderLen == 0 || c.irand(0, 3) == 0;
            int tPos = absent ? -1 : c.irand(0, orderLen - 1);
            int target = absent ? freeNode() : order[tPos];
            if (target == node) target = -1; // nullptr target quirk
            void* ta = target < 0 ? nullptr : (void*)&nodesA[target];
            void* tb = target < 0 ? nullptr : (void*)&nodesB[target];
            if (op == 2) {
                c.expectEq<int>(oInsAfter(&la, &nodesA[node], ta),
                                rInsAfter(&lb, &nodesB[node], tb),
                                "InsertAfterItem ret");
                if (!absent && target >= 0) modelInsertAt(tPos + 1, node);
            } else {
                c.expectEq<int>(oInsBefore(&la, &nodesA[node], ta),
                                rInsBefore(&lb, &nodesB[node], tb),
                                "InsertBeforeItem ret");
                if (!absent && target >= 0) modelInsertAt(tPos, node);
            }
            ++expectCount; // incremented even when not inserted (quirk)
            break;
        }
        case 4: { // remove member by pointer
            int pos = c.irand(0, orderLen - 1);
            int victim = order[pos];
            c.expectEq<int>(oRemove(&la, &nodesA[victim]),
                            rRemove(&lb, &nodesB[victim]), "RemoveItem ret");
            modelRemoveAt(pos); --expectCount;
            break;
        }
        case 5: { // remove head
            c.expectEq<int>(idxOf(nodesA, oRemHead(&la)),
                            idxOf(nodesB, rRemHead(&lb)), "RemoveHead ret");
            modelRemoveAt(0); --expectCount;
            break;
        }
        case 6: { // remove tail (sole item crashes in orig: excluded)
            if (orderLen < 2) break;
            c.expectEq<int>(idxOf(nodesA, oRemTail(&la)),
                            idxOf(nodesB, rRemTail(&lb)), "RemoveTail ret");
            modelRemoveAt(orderLen - 1); --expectCount;
            break;
        }
        case 7: { // GetPrev of a member (this ignored)
            int pos = c.irand(0, orderLen - 1);
            int victim = order[pos];
            c.expectEq<int>(idxOf(nodesA, oPrev(&la, &nodesA[victim])),
                            idxOf(nodesB, rPrev(&lb, &nodesB[victim])),
                            "GetPrev");
            break;
        }
        case 8: { // remove all (items untouched)
            c.expectEq<int>(oRemoveAll(&la), rRemoveAll(&lb),
                            "RemoveAll ret");
            for (int i = 0; i < kNodes; ++i) inList[i] = false;
            orderLen = 0;
            expectCount = 0;
            break;
        }
        default: { // full reset via ctor
            reset();
            break;
        }
        }
        verify("List random op");
    }
}

namespace {

// FxInfo object image (0x30) as in test_hud_fx.cpp: m_timeModeParticle
// 0x0A, interp looped 0x18 / numKeys 0x19 / numAttribs 0x1A /
// times 0x20 / keys 0x28. GetValue called directly, vptr null.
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
using FxGetValueFn = void (*)(void*, float, float, float, float,
                              uint8_t, void*);
// keyKind: 0 = float keys, 1 = int16 keys (32/255), 2 = uint16 (U255)
void runFxInfo(dt::Ctx& c, FxGetValueFn of, FxGetValueFn rf,
               int attribs, int keyKind, size_t outSize,
               const char* what) {
    for (int iter = 0; iter < 250; ++iter) {
        const int keys = iter == 0 ? 1 : c.irand(1, 6);
        const uint8_t looped = (iter % 3 == 0) ? 1 : 0;
        const uint8_t timeMode = (uint8_t)(iter % 3);
        uint16_t times[6];
        uint16_t t = 0;
        for (int k = 0; k < keys; ++k) {
            times[k] = t;
            t = (uint16_t)(t + c.irand(16, 512));
        }
        const float last = times[keys - 1] / 256.f;
        float fstore[8][6];
        int16_t istore[8][6];
        uint16_t ustore[8][6];
        void* ptrs[8];
        for (int a = 0; a < 8; ++a) {
            ptrs[a] = keyKind == 0 ? (void*)fstore[a]
                      : keyKind == 1 ? (void*)istore[a]
                                     : (void*)ustore[a];
            for (int k = 0; k < 6; ++k) {
                fstore[a][k] = c.frand(-100, 100);
                istore[a][k] = (int16_t)c.irand(-30000, 30000);
                ustore[a][k] = (uint16_t)c.irand(0, 65535);
            }
        }
        // Args keep EmRate integral deltas <= time (see source note):
        // d >= max(0, c-a) in the random set.
        struct Args { float a, b, cc, d; uint8_t flag; };
        Args argSets[6] = {
            {0, 0, 0, 1, 0},
            {last * 0.5f, 0.25f, last * 0.5f, last + 1, 1},
            {last + 0.5f, 0.5f, 0.5f, 2, 0},
            {0.25f, 0.5f, 1, 2, 0},
            {1, 1, -0.5f, 0, 255},
            {0, 0, 0, 1, 0},
        };
        float ra = c.frand(0, last + 2), rc = c.frand(-1, last + 2);
        argSets[5] = {ra, c.frand(-1, 2), rc,
                      (rc > ra ? rc - ra : 0.f) + c.frand(0.1f, 3),
                      (uint8_t)c.irand(0, 255)};
        for (auto& ar : argSets) {
            FxInfoObj oa, ob;
            oa.init(timeMode, looped, (int8_t)keys, (int8_t)attribs,
                    times, ptrs);
            ob.init(timeMode, looped, (int8_t)keys, (int8_t)attribs,
                    times, ptrs);
            alignas(8) unsigned char outA[0xA4], outB[0xA4];
            for (size_t i = 0; i < sizeof outA / 4; ++i) {
                float v = (float)i * 0.37f - 3.f;
                std::memcpy(outA + i * 4, &v, 4);
                std::memcpy(outB + i * 4, &v, 4);
            }
            of(oa.buf, ar.a, ar.b, ar.cc, ar.d, ar.flag, outA);
            rf(ob.buf, ar.a, ar.b, ar.cc, ar.d, ar.flag, outB);
            c.expectMem(outA, outB, outSize, what);
        }
    }
}

} // namespace

// ---- FxInfo emission GetValue (EmissionInfo_t out, 0x68) ------------
DT_TEST(hud2, fx_info_emission_getvalue,
        "_ZN14FxInfoEmRate_c8GetValueEffffhPv",
        "_ZN14FxInfoEmSize_c8GetValueEffffhPv",
        "_ZN15FxInfoEmSpeed_c8GetValueEffffhPv",
        "_ZN13FxInfoEmDir_c8GetValueEffffhPv",
        "_ZN15FxInfoEmAngle_c8GetValueEffffhPv",
        "_ZN14FxInfoEmLife_c8GetValueEffffhPv",
        "_ZN13FxInfoEmPos_c8GetValueEffffhPv",
        "_ZN17FxInfoEmWeather_c8GetValueEffffhPv",
        "_ZN18FxInfoEmRotation_c8GetValueEffffhPv") {
    FxGetValueFn oRate, rRate, oSize, rSize, oSpeed, rSpeed, oDir, rDir,
        oAngle, rAngle, oLife, rLife, oPos, rPos, oWeather, rWeather,
        oRot, rRot;
    if (!c.pair("_ZN14FxInfoEmRate_c8GetValueEffffhPv", oRate, rRate)) return;
    if (!c.pair("_ZN14FxInfoEmSize_c8GetValueEffffhPv", oSize, rSize)) return;
    if (!c.pair("_ZN15FxInfoEmSpeed_c8GetValueEffffhPv", oSpeed, rSpeed)) return;
    if (!c.pair("_ZN13FxInfoEmDir_c8GetValueEffffhPv", oDir, rDir)) return;
    if (!c.pair("_ZN15FxInfoEmAngle_c8GetValueEffffhPv", oAngle, rAngle)) return;
    if (!c.pair("_ZN14FxInfoEmLife_c8GetValueEffffhPv", oLife, rLife)) return;
    if (!c.pair("_ZN13FxInfoEmPos_c8GetValueEffffhPv", oPos, rPos)) return;
    if (!c.pair("_ZN17FxInfoEmWeather_c8GetValueEffffhPv", oWeather, rWeather)) return;
    if (!c.pair("_ZN18FxInfoEmRotation_c8GetValueEffffhPv", oRot, rRot)) return;
    // attribs/keyKind from each class header (ctor m_numAttribs).
    runFxInfo(c, oRate, rRate, 1, 0, 0x68, "FxInfoEmRate GetValue");
    runFxInfo(c, oSize, rSize, 7, 1, 0x68, "FxInfoEmSize GetValue");
    runFxInfo(c, oSpeed, rSpeed, 2, 1, 0x68, "FxInfoEmSpeed GetValue");
    runFxInfo(c, oDir, rDir, 3, 1, 0x68, "FxInfoEmDir GetValue");
    runFxInfo(c, oAngle, rAngle, 2, 0, 0x68, "FxInfoEmAngle GetValue");
    runFxInfo(c, oLife, rLife, 2, 2, 0x68, "FxInfoEmLife GetValue");
    runFxInfo(c, oPos, rPos, 3, 0, 0x68, "FxInfoEmPos GetValue");
    runFxInfo(c, oWeather, rWeather, 4, 0, 0x68, "FxInfoEmWeather GetValue");
    runFxInfo(c, oRot, rRot, 2, 0, 0x68, "FxInfoEmRotation GetValue");
}

// ---- FxInfo particle/render GetValue (split for crash isolation) --
DT_TEST(hud2, fx_info_particle_getvalue_a,
        "_ZN16FxInfoRotSpeed_c8GetValueEffffhPv",
        "_ZN16FxInfoFriction_c8GetValueEffffhPv",
        "_ZN13FxInfoTrail_c8GetValueEffffhPv",
        "_ZN18FxInfoSpriteRect_c8GetValueEffffhPv") {
    FxGetValueFn oRot, rRot, oFric, rFric, oTrail, rTrail, oRect, rRect;
    if (!c.pair("_ZN16FxInfoRotSpeed_c8GetValueEffffhPv", oRot, rRot)) return;
    if (!c.pair("_ZN16FxInfoFriction_c8GetValueEffffhPv", oFric, rFric)) return;
    if (!c.pair("_ZN13FxInfoTrail_c8GetValueEffffhPv", oTrail, rTrail)) return;
    if (!c.pair("_ZN18FxInfoSpriteRect_c8GetValueEffffhPv", oRect, rRect)) return;
    runFxInfo(c, oRot, rRot, 4, 0, 0x2C, "FxInfoRotSpeed GetValue");
    runFxInfo(c, oFric, rFric, 1, 1, 0x2C, "FxInfoFriction GetValue");
    runFxInfo(c, oTrail, rTrail, 2, 2, 0xA4, "FxInfoTrail GetValue");
    runFxInfo(c, oRect, rRect, 4, 1, 0xA4, "FxInfoSpriteRect GetValue");
}
DT_TEST(hud2, fx_info_particle_getvalue_b,
        "_ZN16FxInfoHeatHaze_c8GetValueEffffhPv",
        "_ZN18FxInfoUnderwater_c8GetValueEffffhPv",
        "_ZN15FxInfoSelfLit_c8GetValueEffffhPv",
        "_ZN20FxInfoColourBright_c8GetValueEffffhPv") {
    FxGetValueFn oHaze, rHaze, oUnder, rUnder, oSelf, rSelf, oBright, rBright;
    if (!c.pair("_ZN16FxInfoHeatHaze_c8GetValueEffffhPv", oHaze, rHaze)) return;
    if (!c.pair("_ZN18FxInfoUnderwater_c8GetValueEffffhPv", oUnder, rUnder)) return;
    if (!c.pair("_ZN15FxInfoSelfLit_c8GetValueEffffhPv", oSelf, rSelf)) return;
    if (!c.pair("_ZN20FxInfoColourBright_c8GetValueEffffhPv", oBright, rBright)) return;
    runFxInfo(c, oHaze, rHaze, 0, 0, 0xA4, "FxInfoHeatHaze GetValue");
    runFxInfo(c, oUnder, rUnder, 0, 0, 0x2C, "FxInfoUnderwater GetValue");
    runFxInfo(c, oSelf, rSelf, 0, 0, 0xA4, "FxInfoSelfLit GetValue");
    runFxInfo(c, oBright, rBright, 5, 2, 0xA4, "FxInfoColourBright GetValue");
}
namespace {
// FxInfoDir_c::GetValue -> RwV3dLength -> SqrtApprox derefs
// RwEngineInstance + vector module globals unchecked; with no
// engine opened both sides segfault (same trap as RtQuat in
// test_animation.cpp). Fabricate one engine block per side and
// run each side's own module-open functions on it.
bool setupRwEngine(dt::Ctx& c) {
    static bool done = false;
    if (done) return true;
    using OpenFn = void* (*)(void*, int32_t, int32_t);
    using MemOpenFn = int32_t (*)(const void*);
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    OpenFn oErr, rErr, oVec, rVec, oMat, rMat;
    MemOpenFn oMem, rMem;
    void *oAlloc, *rAlloc, *oFree, *rFree;
    if (!oEng || !rEng ||
        !c.pair("_Z12_rwErrorOpenPvii", oErr, rErr) ||
        !c.pair("_Z13_rwVectorOpenPvii", oVec, rVec) ||
        !c.pair("_Z13_rwMatrixOpenPvii", oMat, rMat) ||
        !c.pair("_Z13_rwMemoryOpenPK17RwMemoryFunctions", oMem, rMem) ||
        !c.pair("_Z20_rwFreeListAllocRealP10RwFreeList", oAlloc, rAlloc) ||
        !c.pair("_Z19_rwFreeListFreeRealP10RwFreeListPv", oFree, rFree))
        return false;
    alignas(16) static unsigned char oBlock[0x800];
    alignas(16) static unsigned char rBlock[0x800];
    struct Side {
        unsigned char* block;
        void** engine;
        OpenFn err, vec, mat;
        MemOpenFn mem;
        void* alloc;
        void* freeFn;
    };
    const Side sides[] = {
        {oBlock, oEng, oErr, oVec, oMat, oMem, oAlloc, oFree},
        {rBlock, rEng, rErr, rVec, rMat, rMem, rAlloc, rFree},
    };
    for (const Side& sd : sides) {
        std::memset(sd.block, 0, 0x800);
        put<void*>(sd.block, 0x248,
                   reinterpret_cast<void*>(&std::malloc));
        put<void*>(sd.block, 0x250,
                   reinterpret_cast<void*>(&std::free));
        put<void*>(sd.block, 0x258,
                   reinterpret_cast<void*>(&std::realloc));
        put<void*>(sd.block, 0x260,
                   reinterpret_cast<void*>(&std::calloc));
        put<void*>(sd.block, 0x268, sd.alloc);
        put<void*>(sd.block, 0x270, sd.freeFn);
        *sd.engine = sd.block;
        sd.mem(nullptr);
        sd.err(sd.block, 0x400, 0x8);
        sd.vec(sd.block, 0x410, 0x30); // sqrt/invSqrt tables
        sd.mat(sd.block, 0x440, 0x28);
    }
    done = true;
    return true;
}
} // namespace
DT_TEST(hud2, fx_info_particle_getvalue_c,
        "_ZN19FxInfoColourRange_c8GetValueEffffhPv",
        "_ZN13FxInfoSmoke_c8GetValueEffffhPv",
        "_ZN11FxInfoDir_c8GetValueEffffhPv",
        "_ZN19FxInfoAnimTexture_c8GetValueEffffhPv") {
    FxGetValueFn oRange, rRange, oSmoke, rSmoke, oDir, rDir, oAnim, rAnim;
    if (!c.pair("_ZN19FxInfoColourRange_c8GetValueEffffhPv", oRange, rRange)) return;
    if (!c.pair("_ZN13FxInfoSmoke_c8GetValueEffffhPv", oSmoke, rSmoke)) return;
    if (!c.pair("_ZN11FxInfoDir_c8GetValueEffffhPv", oDir, rDir)) return;
    if (!c.pair("_ZN19FxInfoAnimTexture_c8GetValueEffffhPv", oAnim, rAnim)) return;
    runFxInfo(c, oRange, rRange, 7, 2, 0xA4, "FxInfoColourRange GetValue");
    runFxInfo(c, oSmoke, rSmoke, 8, 2, 0xA4, "FxInfoSmoke GetValue");
    if (!setupRwEngine(c)) return; // FxInfoDir uses RwV3dLength
    runFxInfo(c, oDir, rDir, 3, 0, 0xA4, "FxInfoDir GetValue");
    runFxInfo(c, oAnim, rAnim, 1, 1, 0xA4, "FxInfoAnimTexture GetValue");
}

namespace {
// Seed 80 CWeaponInfo slots (0x70 each) identically on both
// sides: fireType cycles, model ids -1 (no AddRef), clip ammo
// varies incl. negative/zero.
bool seedWeaponInfo(dt::Ctx& c) {
    unsigned char *oInfo, *rInfo;
    if (!pairData(c, "aWeaponInfo", oInfo, rInfo)) return false;
    const size_t kInfoBytes = 80 * 0x70;
    fillPattern(oInfo, kInfoBytes, 0x9EA90u);
    fillPattern(rInfo, kInfoBytes, 0x9EA90u);
    for (int i = 0; i < 80; ++i) {
        for (unsigned char* base : {oInfo, rInfo}) {
            unsigned char* s = base + i * 0x70;
            put<int32_t>(s, 0x00, i % 6);            // m_eFireType
            put<int32_t>(s, 0x0C, -1);               // m_modelId
            put<int32_t>(s, 0x10, -1);               // m_modelId2
            put<int16_t>(s, 0x20, (int16_t)((i * 37) % 500 - 100));
        }
    }

    return true;
}
} // namespace

// ---- CWeapon predicates (split for crash isolation) ---------------
DT_TEST(weapon2, weapon_predicates,
        "_ZNK7CWeapon11IsTypeMeleeEv",
        "_ZN7CWeapon13IsType2HandedEv",
        "_ZN7CWeapon16IsTypeProjectileEv",
        "_ZN7CWeapon19CanBeUsedFor2PlayerEv",
        "_ZN7CWeapon19CanBeUsedFor2PlayerE11eWeaponType",
        "_ZN7CWeapon21HasWeaponAmmoToBeUsedEv") {
    using PredFn = bool (*)(void*);
    using PredTypeFn = bool (*)(int);
    PredFn oMelee, rMelee, o2H, r2H, oProj, rProj, oCan2P, rCan2P,
        oHasAmmo, rHasAmmo;
    PredTypeFn oCan2PT, rCan2PT;
    if (!c.pair("_ZNK7CWeapon11IsTypeMeleeEv", oMelee, rMelee)) return;
    if (!c.pair("_ZN7CWeapon13IsType2HandedEv", o2H, r2H)) return;
    if (!c.pair("_ZN7CWeapon16IsTypeProjectileEv", oProj, rProj)) return;
    if (!c.pair("_ZN7CWeapon19CanBeUsedFor2PlayerEv", oCan2P, rCan2P)) return;
    if (!c.pair("_ZN7CWeapon19CanBeUsedFor2PlayerE11eWeaponType", oCan2PT, rCan2PT)) return;
    if (!c.pair("_ZN7CWeapon21HasWeaponAmmoToBeUsedEv", oHasAmmo, rHasAmmo)) return;
    if (!seedWeaponInfo(c)) return;

    // Pure mask predicates over the whole type range and beyond.
    alignas(8) unsigned char wa[0x20], wb[0x20]; // CWeapon size
    for (int type = -100; type <= 200; ++type) {
        fillPattern(wa, sizeof wa, 0x1111u);
        fillPattern(wb, sizeof wb, 0x1111u);
        put<int32_t>(wa, 0, type); put<int32_t>(wb, 0, type);
        put<int32_t>(wa, 0x0C, type & 1); put<int32_t>(wb, 0x0C, type & 1);
        c.expectEq<int>(o2H(wa), r2H(wb), "IsType2Handed sweep");
        c.expectEq<int>(oProj(wa), rProj(wb), "IsTypeProjectile sweep");
        c.expectEq<int>(oCan2P(wa), rCan2P(wb), "CanBeUsedFor2Player sweep");
        c.expectEq<int>(oCan2PT(type), rCan2PT(type),
                        "CanBeUsedFor2Player(type) sweep");
        c.expectEq<int>(oHasAmmo(wa), rHasAmmo(wb),
                        "HasWeaponAmmoToBeUsed sweep");
    }
    for (int type : {INT32_MIN, INT32_MIN + 9, -1, 47, 58, INT32_MAX})
        c.expectEq<int>(oCan2PT(type), rCan2PT(type),
                        "CanBeUsedFor2Player(type) extreme");
    // IsTypeMelee reads seeded fireType (type = slot index, skill 1).
    for (int type = 0; type < 80; ++type) {
        fillSentinel(wa, sizeof wa); fillSentinel(wb, sizeof wb);
        put<int32_t>(wa, 0, type); put<int32_t>(wb, 0, type);
        c.expectEq<int>(oMelee(wa), rMelee(wb), "IsTypeMelee seeded");
    }

}

DT_TEST(weapon2, weapon_ctor_reload_init,
        "_ZN7CWeaponC1E11eWeaponTypei",
        "_ZN7CWeaponC2E11eWeaponTypei",
        "_ZN7CWeapon6ReloadEP4CPed",
        "_ZN7CWeapon10InitialiseE11eWeaponTypeiP4CPed",
        "_ZN7CWeapon8ShutdownEv") {
    using CtorFn = void (*)(void*, int, int);
    using ReloadFn = void (*)(void*, void*);
    using InitFn = void (*)(void*, int, int, void*);
    using ThisFn = void (*)(void*);
    CtorFn oC1, rC1, oC2, rC2;
    ReloadFn oReload, rReload;
    InitFn oInit, rInit;
    ThisFn oShutdown, rShutdown;
    if (!c.pair("_ZN7CWeaponC1E11eWeaponTypei", oC1, rC1)) return;
    if (!c.pair("_ZN7CWeaponC2E11eWeaponTypei", oC2, rC2)) return;
    if (!c.pair("_ZN7CWeapon6ReloadEP4CPed", oReload, rReload)) return;
    if (!c.pair("_ZN7CWeapon10InitialiseE11eWeaponTypeiP4CPed", oInit, rInit)) return;
    if (!c.pair("_ZN7CWeapon8ShutdownEv", oShutdown, rShutdown)) return;
    if (!seedWeaponInfo(c)) return;
    alignas(8) unsigned char wa[0x20], wb[0x20]; // CWeapon size

    const int ammoEdge[] = {0, 1, -1, 17, 100, 99999, 100000, INT32_MAX,
                            INT32_MIN, -99999};
    for (int trial = 0; trial < 2; ++trial)
        for (int type = 0; type < 80; type += 7)
            for (int ammo : ammoEdge) {
                fillSentinel(wa, sizeof wa); fillSentinel(wb, sizeof wb);
                if (trial == 0) { oC1(wa, type, ammo); rC1(wb, type, ammo); }
                else { oC2(wa, type, ammo); rC2(wb, type, ammo); }
                c.expectMem(wa, wb, sizeof wa, "CWeapon ctor edge");
            }
    for (int i = 0; i < 800; ++i) {
        int type = c.irand(0, 79);
        int ammo = c.irand(-200000, 200000);
        fillSentinel(wa, sizeof wa); fillSentinel(wb, sizeof wb);
        oC1(wa, type, ammo); rC1(wb, type, ammo);
        c.expectMem(wa, wb, sizeof wa, "CWeapon ctor random");
        // Reload(nullptr): skill defaults to 1.
        int total = c.irand(-1000, 100000);
        put<int32_t>(wa, 0x0C, total); put<int32_t>(wb, 0x0C, total);
        oReload(wa, nullptr); rReload(wb, nullptr);
        c.expectMem(wa, wb, sizeof wa, "CWeapon::Reload random");
        // Initialise(type, ammo, nullptr); first-person flag (0x14)
        // is not cleared by Initialise (quirk) - sentinel covers it.
        int type2 = c.irand(0, 79);
        int ammo2 = c.irand(-200000, 200000);
        oInit(wa, type2, ammo2, nullptr);
        rInit(wb, type2, ammo2, nullptr);
        c.expectMem(wa, wb, sizeof wa, "CWeapon::Initialise random");
        oShutdown(wa); rShutdown(wb);
        c.expectMem(wa, wb, sizeof wa, "CWeapon::Shutdown random");
    }
}

DT_TEST(weapon2, weapon_stop_static,
        "_ZN7CWeapon16StopWeaponEffectEv",
        "_ZN7CWeapon12StaticUpdateEv") {
    using ThisFn = void (*)(void*);
    using VoidFn = void (*)();
    ThisFn oStop, rStop;
    VoidFn oStatic, rStatic;
    uint8_t *oTakePhoto, *rTakePhoto;
    int32_t *oFrames, *rFrames;
    if (!c.pair("_ZN7CWeapon16StopWeaponEffectEv", oStop, rStop)) return;
    if (!c.pair("_ZN7CWeapon12StaticUpdateEv", oStatic, rStatic)) return;
    if (!pairData(c, "_ZN7CWeapon13ms_bTakePhotoE", oTakePhoto, rTakePhoto)) return;
    if (!pairData(c, "_ZN7CWeapon18m_nTakePhotoFramesE", oFrames, rFrames)) return;
    alignas(8) unsigned char wa[0x20], wb[0x20]; // CWeapon size

    // StopWeaponEffect: null fx (any type) and type 18 with fake fx
    // (never killed; original exempts 0x12, TERAMATI). Live-fx kill
    // path excluded (header note).
    for (int type : {0, 16, 17, 18, 22, 37, 46}) {
        fillPattern(wa, sizeof wa, 0x2222u);
        fillPattern(wb, sizeof wb, 0x2222u);
        put<int32_t>(wa, 0, type); put<int32_t>(wb, 0, type);
        put<void*>(wa, 0x18, nullptr); put<void*>(wb, 0x18, nullptr);
        oStop(wa); rStop(wb);
        c.expectMem(wa, wb, sizeof wa, "StopWeaponEffect null fx");
    }
    {
        fillPattern(wa, sizeof wa, 0x3333u);
        fillPattern(wb, sizeof wb, 0x3333u);
        put<int32_t>(wa, 0, 18); put<int32_t>(wb, 0, 18); // exempt type
        void* fake = reinterpret_cast<void*>((uintptr_t)0xABCDE0);
        put<void*>(wa, 0x18, fake); put<void*>(wb, 0x18, fake);
        oStop(wa); rStop(wb);
        c.expectMem(wa, wb, sizeof wa, "StopWeaponEffect type18 no-kill");
    }
    // StaticUpdate photo-frame countdown on seeded statics.
    const struct { uint8_t take; int32_t frames; } photoEdge[] = {
        {0, 0}, {0, 1}, {0, 5}, {1, 0}, {1, 1}, {1, 2}, {1, -3},
        {0, -1}, {255, 100}, {1, INT32_MAX},
    };
    for (auto& pe : photoEdge) {
        *oTakePhoto = *rTakePhoto = pe.take;
        *oFrames = *rFrames = pe.frames;
        for (int step = 0; step < 4; ++step) {
            oStatic(); rStatic();
            c.expectEq<int>(*oTakePhoto, *rTakePhoto,
                            "StaticUpdate takePhoto");
            c.expectEq<int>(*oFrames, *rFrames, "StaticUpdate frames");
        }
    }
}

// ---- CWeaponEffects crosshair slots (seeded gCrossHair + timer) ----
DT_TEST(weapon2, weapon_effects_crosshair,
        "_ZN14CWeaponEffectsC1Ev",
        "_ZN14CWeaponEffectsC2Ev",
        "_ZN14CWeaponEffectsD1Ev",
        "_ZN14CWeaponEffectsD2Ev",
        "_ZN14CWeaponEffects10IsLockedOnEi",
        "_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh",
        "_ZN14CWeaponEffects14ClearCrossHairEi",
        "_ZN14CWeaponEffects15ClearCrossHairsEv",
        "_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi",
        "_ZN14CWeaponEffects18ClearAllCrosshairsEv") {
    using ThisFn = void (*)(void*);
    using LockedFn = uint8_t (*)(int);
    using MarkFn = void (*)(int, Vec3, uint8_t, uint8_t, uint8_t,
                            uint8_t, float, uint8_t);
    using ClearFn = void (*)(int);
    using VoidFn = void (*)();
    ThisFn oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2;
    LockedFn oLocked, rLocked;
    MarkFn oMark, rMark;
    ClearFn oClear, rClear, oClearImm, rClearImm;
    VoidFn oClearAll2, rClearAll2, oClearAll, rClearAll;
    unsigned char *oHair, *rHair;
    uint32_t *oTimer, *rTimer;
    if (!c.pair("_ZN14CWeaponEffectsC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN14CWeaponEffectsC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN14CWeaponEffectsD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN14CWeaponEffectsD2Ev", oD2, rD2)) return;
    if (!c.pair("_ZN14CWeaponEffects10IsLockedOnEi", oLocked, rLocked)) return;
    if (!c.pair("_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh", oMark, rMark)) return;
    if (!c.pair("_ZN14CWeaponEffects14ClearCrossHairEi", oClear, rClear)) return;
    if (!c.pair("_ZN14CWeaponEffects15ClearCrossHairsEv", oClearAll2, rClearAll2)) return;
    if (!c.pair("_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi", oClearImm, rClearImm)) return;
    if (!c.pair("_ZN14CWeaponEffects18ClearAllCrosshairsEv", oClearAll, rClearAll)) return;
    if (!pairData(c, "gCrossHair", oHair, rHair)) return;
    if (!pairData(c, "_ZN6CTimer22m_snTimeInMillisecondsE", oTimer, rTimer)) return;

    for (int trial = 0; trial < 2; ++trial) {
        alignas(8) unsigned char a[0x2C], b[0x2C];
        fillPattern(a, sizeof a, 0x4444u);
        fillPattern(b, sizeof b, 0x4444u);
        if (trial == 0) { oC1(a); rC1(b); } else { oC2(a); rC2(b); }
        // m_vecTargetPos (0x08..0x13) excluded: rev CVector
        // NSDMI zeroes it, orig ctor is a bare ret (documented
        // deviation, same class as FxSphere centre).
        c.expectMem(a, b, 0x08, "CWeaponEffects ctor empty head");
        c.expectMem(a + 0x14, b + 0x14, sizeof a - 0x14,
                    "CWeaponEffects ctor empty tail");
        if (trial == 0) { oD1(a); rD1(b); } else { oD2(a); rD2(b); }
        c.expectMem(a, b, 0x08, "CWeaponEffects dtor empty head");
        c.expectMem(a + 0x14, b + 0x14, sizeof a - 0x14,
                    "CWeaponEffects dtor empty tail");
    }
    const size_t kHairBytes = 2 * 0x2C;
    auto seed = [&]() {
        fillPattern(oHair, kHairBytes, 0xC2055u);
        fillPattern(rHair, kHairBytes, 0xC2055u);
    };
    auto cmpHair = [&](const char* what) {
        c.expectMem(oHair, rHair, kHairBytes, what);
    };
    // IsLockedOn: (uint8)(int32)m_bLockedOn at slot+0x24.
    seed();
    const float lockEdge[] = {0.f, 0.5f, 0.999f, 1.f, 1.5f, -0.5f, -1.f,
                              255.f, 256.f, 1e30f, kNaN, kInf};
    for (float v : lockEdge)
        for (int slot = 0; slot < 2; ++slot) {
            put<float>(oHair + slot * 0x2C, 0x24, v);
            put<float>(rHair + slot * 0x2C, 0x24, v);
            c.expectEq<int>(oLocked(slot), rLocked(slot), "IsLockedOn edge");
        }
    const uint32_t timerEdge[] = {0, 1, 99, 100, 400, 100000,
                                  0xFFFFFF00u, 0xFFFFFFFFu};
    for (uint32_t timer : timerEdge) {
        seed();
        *oTimer = *rTimer = timer;
        oClear(0); rClear(0);
        oClear(1); rClear(1);
        cmpHair("ClearCrossHair timer edge");
        seed();
        oClearImm(0); rClearImm(0);
        oClearImm(1); rClearImm(1);
        cmpHair("ClearCrossHairImmediately timer edge");
        seed();
        oClearAll(); rClearAll();
        cmpHair("ClearAllCrosshairs timer edge");
        seed();
        oClearAll2(); rClearAll2();
        cmpHair("ClearCrossHairs edge");
    }
    for (int i = 0; i < 600; ++i) {
        seed();
        *oTimer = *rTimer = (uint32_t)c.irand(0, INT32_MAX);
        int slot = c.irand(0, 1);
        Vec3 pos{c.frand(-3000, 3000), c.frand(-3000, 3000),
                 c.frand(-100, 500)};
        uint8_t rgba[4] = {(uint8_t)c.irand(0, 255),
                           (uint8_t)c.irand(0, 255),
                           (uint8_t)c.irand(0, 255),
                           (uint8_t)c.irand(0, 255)};
        float scale = c.frand(-5, 5);
        uint8_t type = (uint8_t)c.irand(0, 255);
        oMark(slot, pos, rgba[0], rgba[1], rgba[2], rgba[3], scale, type);
        rMark(slot, pos, rgba[0], rgba[1], rgba[2], rgba[3], scale, type);
        cmpHair("MarkTarget random");
        c.expectEq<int>(oLocked(slot), rLocked(slot), "IsLockedOn random");
        int op = c.irand(0, 3);
        if (op == 0) { oClear(slot); rClear(slot); }
        else if (op == 1) { oClearImm(slot); rClearImm(slot); }
        else if (op == 2) { oClearAll(); rClearAll(); }
        else { oClearAll2(); rClearAll2(); }
        cmpHair("crosshair clear random");
    }
}

// ---- Projectile/Shot/Bullet/Explosion slot helpers ------------------
DT_TEST(weapon2, projectile_shot_bullet_explosion,
        "_ZN15CProjectileInfo10InitialiseEv",
        "_ZN15CProjectileInfo8ShutdownEv",
        "_ZN15CProjectileInfo17GetProjectileInfoEi",
        "_ZN15CProjectileInfo14RemoveFXSystemEh",
        "_ZN15CProjectileInfo19IsProjectileInRangeEffffffb",
        "_ZN9CShotInfo10InitialiseEv",
        "_ZN9CShotInfo8ShutdownEv",
        "_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_",
        "_ZN9CShotInfo26GetPositionOfPossibleFlameEhR7CVector",
        "_ZN11CBulletInfo10InitialiseEv",
        "_ZN11CBulletInfo8ShutdownEv",
        "_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_",
        "_ZN10CExplosion10InitialiseEv",
        "_ZN10CExplosion18ClearAllExplosionsEv",
        "_ZN10CExplosion8ShutdownEv",
        "_ZN10CExplosion25GetExplosionActiveCounterEh",
        "_ZN10CExplosion27ResetExplosionActiveCounterEh",
        "_ZN10CExplosion22DoesExplosionMakeSoundEh",
        "_ZN10CExplosion16GetExplosionTypeEh",
        "_ZN10CExplosion20GetExplosionPositionEh",
        "_ZN10CExplosion22TestForExplosionInAreaEiffffff",
        "_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf") {
    using VoidFn = void (*)();
    using GetInfoFn = void* (*)(int);
    using RemoveFxFn = void (*)(void*, uint8_t);
    using InRangeFn = bool (*)(float, float, float, float, float, float,
                               bool);
    using AddShotFn = bool (*)(void*, int, Vec3, Vec3);
    using FlameFn = uint8_t (*)(uint8_t, Vec3*);
    using AddBulletFn = bool (*)(void*, int, Vec3, Vec3);
    using ExplU8Fn = uint8_t (*)(uint8_t);
    using ExplVoidU8Fn = void (*)(uint8_t);
    using ExplTypeFn = int32_t (*)(uint8_t);
    using ExplPosFn = Vec3* (*)(uint8_t);
    using ExplAreaFn = bool (*)(int, float, float, float, float, float,
                                float);
    using ExplRemoveFn = void (*)(Vec3, float);
    VoidFn oProjInit, rProjInit, oProjShut, rProjShut, oShotInit,
        rShotInit, oShotShut, rShotShut, oBulInit, rBulInit, oBulShut,
        rBulShut, oExplInit, rExplInit, oExplClear, rExplClear,
        oExplShut, rExplShut;
    GetInfoFn oGetInfo, rGetInfo;
    RemoveFxFn oRemoveFx, rRemoveFx;
    InRangeFn oInRange, rInRange;
    AddShotFn oAddShot, rAddShot;
    FlameFn oFlame, rFlame;
    AddBulletFn oAddBullet, rAddBullet;
    ExplU8Fn oExplCounter, rExplCounter, oExplSound, rExplSound;
    ExplVoidU8Fn oExplReset, rExplReset;
    ExplTypeFn oExplType, rExplType;
    ExplPosFn oExplPos, rExplPos;
    ExplAreaFn oExplArea, rExplArea;
    ExplRemoveFn oExplRemove, rExplRemove;
    unsigned char *oGaProj, *rGaProj, *oInfo, *rInfo;
    void **oApProj, **rApProj;
    float *oRandTab, *rRandTab;
    uint32_t *oTimer, *rTimer;
    if (!c.pair("_ZN15CProjectileInfo10InitialiseEv", oProjInit, rProjInit)) return;
    if (!c.pair("_ZN15CProjectileInfo8ShutdownEv", oProjShut, rProjShut)) return;
    if (!c.pair("_ZN15CProjectileInfo17GetProjectileInfoEi", oGetInfo, rGetInfo)) return;
    if (!c.pair("_ZN15CProjectileInfo14RemoveFXSystemEh", oRemoveFx, rRemoveFx)) return;
    if (!c.pair("_ZN15CProjectileInfo19IsProjectileInRangeEffffffb", oInRange, rInRange)) return;
    if (!c.pair("_ZN9CShotInfo10InitialiseEv", oShotInit, rShotInit)) return;
    if (!c.pair("_ZN9CShotInfo8ShutdownEv", oShotShut, rShotShut)) return;
    if (!c.pair("_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_", oAddShot, rAddShot)) return;
    if (!c.pair("_ZN9CShotInfo26GetPositionOfPossibleFlameEhR7CVector", oFlame, rFlame)) return;
    if (!c.pair("_ZN11CBulletInfo10InitialiseEv", oBulInit, rBulInit)) return;
    if (!c.pair("_ZN11CBulletInfo8ShutdownEv", oBulShut, rBulShut)) return;
    if (!c.pair("_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_", oAddBullet, rAddBullet)) return;
    if (!c.pair("_ZN10CExplosion10InitialiseEv", oExplInit, rExplInit)) return;
    if (!c.pair("_ZN10CExplosion18ClearAllExplosionsEv", oExplClear, rExplClear)) return;
    if (!c.pair("_ZN10CExplosion8ShutdownEv", oExplShut, rExplShut)) return;
    if (!c.pair("_ZN10CExplosion25GetExplosionActiveCounterEh", oExplCounter, rExplCounter)) return;
    if (!c.pair("_ZN10CExplosion27ResetExplosionActiveCounterEh", oExplReset, rExplReset)) return;
    if (!c.pair("_ZN10CExplosion22DoesExplosionMakeSoundEh", oExplSound, rExplSound)) return;
    if (!c.pair("_ZN10CExplosion16GetExplosionTypeEh", oExplType, rExplType)) return;
    if (!c.pair("_ZN10CExplosion20GetExplosionPositionEh", oExplPos, rExplPos)) return;
    if (!c.pair("_ZN10CExplosion22TestForExplosionInAreaEiffffff", oExplArea, rExplArea)) return;
    if (!c.pair("_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf", oExplRemove, rExplRemove)) return;
    if (!pairData(c, "gaProjectileInfo", oGaProj, rGaProj)) return;
    if (!pairData(c, "_ZN15CProjectileInfo15ms_apProjectileE", oApProj, rApProj)) return;
    if (!pairData(c, "aWeaponInfo", oInfo, rInfo)) return;
    if (!pairData(c, "_ZN9CShotInfo14ms_afRandTableE", oRandTab, rRandTab)) return;
    if (!pairData(c, "_ZN6CTimer22m_snTimeInMillisecondsE", oTimer, rTimer)) return;

    // Explosion getters on the fresh (zero) then Initialise state.
    // Slot array is TU-static: no seeding possible (header note).
    auto explGetters = [&](const char* what) {
        for (int i = 0; i < 16; ++i) {
            c.expectEq<int>(oExplCounter((uint8_t)i),
                            rExplCounter((uint8_t)i), what);
            c.expectEq<int>(oExplSound((uint8_t)i),
                            rExplSound((uint8_t)i), what);
            c.expectEq<int>(oExplType((uint8_t)i),
                            rExplType((uint8_t)i), what);
            Vec3* pa = oExplPos((uint8_t)i);
            Vec3* pb = rExplPos((uint8_t)i);
            c.expectMem(pa, pb, sizeof(Vec3), what);
        }
    };
    explGetters("explosion getters fresh state");
    oExplInit(); rExplInit();
    explGetters("explosion getters after Initialise");
    for (int i = 0; i < 16; ++i) {
        oExplReset((uint8_t)i); rExplReset((uint8_t)i);
    }
    explGetters("explosion getters after Reset counter");
    oExplClear(); rExplClear();
    explGetters("explosion getters after ClearAll");
    oExplShut(); rExplShut();
    explGetters("explosion getters after Shutdown");
    for (int i = 0; i < 300; ++i) {
        int type = c.irand(-2, 20);
        float x1 = c.frand(-100, 0), x2 = c.frand(0, 100);
        float y1 = c.frand(-100, 0), y2 = c.frand(0, 100);
        float z1 = c.frand(-100, 0), z2 = c.frand(0, 100);
        c.expectEq<int>(oExplArea(type, x1, x2, y1, y2, z1, z2),
                        rExplArea(type, x1, x2, y1, y2, z1, z2),
                        "TestForExplosionInArea inactive");
        Vec3 pos{c.frand(-100, 100), c.frand(-100, 100),
                 c.frand(-100, 100)};
        float radius = c.frand(-10, 100);
        oExplRemove(pos, radius); rExplRemove(pos, radius);
    }
    explGetters("explosion getters after area ops");

    // Projectile slots: 32 x 0x38, type 0x00, owner 0x08, target
    // 0x10, expires 0x18, active 0x1C, OldCoors 0x20, fx 0x30.
    const size_t kGaBytes = 32 * 0x38;
    // Fake projectile objects: matrix ptr +0x18 null, pos at +0x08.
    alignas(8) unsigned char projA[32][0x40], projB[32][0x40];
    auto seedProj = [&]() {
        fillPattern(oGaProj, kGaBytes, 0x9A11u);
        fillPattern(rGaProj, kGaBytes, 0x9A11u);
        for (int i = 0; i < 32; ++i) {
            fillPattern(projA[i], 0x40, 0xB00u + i);
            fillPattern(projB[i], 0x40, 0xB00u + i);
            put<void*>(projA[i], 0x18, nullptr);
            put<void*>(projB[i], 0x18, nullptr);
            Vec3 pos{(float)(i * 10 - 160), (float)(i * 5 - 80),
                     (float)i};
            put<Vec3>(projA[i], 0x08, pos);
            put<Vec3>(projB[i], 0x08, pos);
            oApProj[i] = projA[i];
            rApProj[i] = projB[i];
            for (unsigned char* base : {oGaProj, rGaProj}) {
                unsigned char* s = base + i * 0x38;
                put<int32_t>(s, 0x00, 16 + (i % 8)); // grenade..+7
                s[0x1C] = (i % 3 != 0) ? 1 : 0;      // active
                put<void*>(s, 0x30, nullptr);        // fx
            }
        }
    };
    seedProj();
    for (int i = 0; i < 32; ++i)
        for (int j = 0; j < 32; j += 7) {
            long long da = (char*)oGetInfo(i) - (char*)oGetInfo(j);
            long long db = (char*)rGetInfo(i) - (char*)rGetInfo(j);
            c.expectEq<long long>(da, db, "GetProjectileInfo stride");
        }
    for (int i = 0; i < 600; ++i) {
        float x1 = c.frand(-200, 0), x2 = c.frand(0, 200);
        float y1 = c.frand(-100, 0), y2 = c.frand(0, 100);
        float z1 = c.frand(-10, 0), z2 = c.frand(0, 40);
        c.expectEq<int>(oInRange(x1, x2, y1, y2, z1, z2, false),
                        rInRange(x1, x2, y1, y2, z1, z2, false),
                        "IsProjectileInRange random");
        // remove=true only with a box that excludes everything:
        // in-range removal deletes real projectiles (header note).
        c.expectEq<int>(
            oInRange(10000.f, 10001.f, 0, 1, 0, 1, true),
            rInRange(10000.f, 10001.f, 0, 1, 0, 1, true),
            "IsProjectileInRange remove empty box");
    }
    c.expectMem(oGaProj, rGaProj, kGaBytes,
                "projectile slots unchanged by range queries");
    // RemoveFXSystem with null fx, both destroy values.
    for (uint8_t destroy : {(uint8_t)0, (uint8_t)1, (uint8_t)255}) {
        alignas(8) unsigned char a[0x38], b[0x38];
        fillPattern(a, sizeof a, 0xF00Du);
        fillPattern(b, sizeof b, 0xF00Du);
        put<void*>(a, 0x30, nullptr); put<void*>(b, 0x30, nullptr);
        oRemoveFx(a, destroy); rRemoveFx(b, destroy);
        c.expectMem(a, b, sizeof a, "RemoveFXSystem null fx");
    }
    // Shutdown with all fx null; Initialise quirk fields preserved.
    seedProj();
    oProjShut(); rProjShut();
    c.expectMem(oGaProj, rGaProj, kGaBytes, "Projectile Shutdown fx null");
    oProjInit(); rProjInit();
    c.expectMem(oGaProj, rGaProj, kGaBytes, "Projectile Initialise slots");
    c.expectMem(oApProj, rApProj, 32 * sizeof(void*),
                "Projectile Initialise clears ms_apProjectile");

    // Seed weapon info + rand table + timer for Shot/Bullet.
    fillPattern(oInfo, 80 * 0x70, 0x5107u);
    fillPattern(rInfo, 80 * 0x70, 0x5107u);
    for (int i = 0; i < 80; ++i)
        for (unsigned char* base : {oInfo, rInfo}) {
            unsigned char* s = base + i * 0x70;
            put<int32_t>(s, 0x18, (i % 3 == 0) ? 0x20000 : 0); // flags
            put<int16_t>(s, 0x22, (int16_t)(i * 3 - 50));      // damage
            put<float>(s, 0x5C, 10.f + i);                     // speed
            put<float>(s, 0x60, 0.5f + i * 0.1f);              // radius
            put<float>(s, 0x64, 100.f + i * 10.f);             // lifespan
            put<float>(s, 0x68, (i % 2) ? 0.25f : 0.f);        // spread
        }
    for (int i = 0; i < 20; ++i)
        oRandTab[i] = rRandTab[i] = -0.05f + i * 0.005f;
    *oTimer = *rTimer = 123456;
    void* fakeOwner = reinterpret_cast<void*>((uintptr_t)0x0BEEF0);

    // Bullet: all 8 slots usable, then full (wave-2 fix).
    oBulInit(); rBulInit();
    for (int i = 0; i < 12; ++i) {
        Vec3 pos{(float)i, 1.f, 2.f}, vel{3.f, 4.f, 5.f};
        int type = 22 + (i % 10);
        c.expectEq<int>(oAddBullet(fakeOwner, type, pos, vel),
                        rAddBullet(fakeOwner, type, pos, vel),
                        "AddBullet sequence");
    }
    oBulShut(); rBulShut();
    oBulInit(); rBulInit(); // re-init frees the slots again
    for (int i = 0; i < 12; ++i) {
        Vec3 pos{c.frand(-100, 100), c.frand(-100, 100),
                 c.frand(-100, 100)};
        Vec3 vel{c.frand(-10, 10), c.frand(-10, 10), c.frand(-10, 10)};
        int type = c.irand(0, 79);
        void* owner = c.irand(0, 1) ? fakeOwner : nullptr;
        c.expectEq<int>(oAddBullet(owner, type, pos, vel),
                        rAddBullet(owner, type, pos, vel),
                        "AddBullet random sequence");
    }

    // Shot: 100 slots; srand-sync because spread jitter uses rand().
    oShotInit(); rShotInit();
    {
        Vec3 origin{10.f, 20.f, 30.f}, target{40.f, 20.f, 30.f};
        std::srand(4242);
        bool ra = oAddShot(fakeOwner, 37, origin, target); // flamethrower
        std::srand(4242);
        bool rb = rAddShot(fakeOwner, 37, origin, target);
        c.expectEq<int>(ra, rb, "AddShot flamethrower");
        Vec3 fa, fb;
        fillSentinel(&fa, sizeof fa); fillSentinel(&fb, sizeof fb);
        c.expectEq<int>(oFlame(0, &fa), rFlame(0, &fb),
                        "GetPositionOfPossibleFlame flame slot");
        c.expectMem(&fa, &fb, sizeof(Vec3), "flame position");
        for (int idx : {1, 50, 99}) {
            fillSentinel(&fa, sizeof fa); fillSentinel(&fb, sizeof fb);
            c.expectEq<int>(oFlame((uint8_t)idx, &fa),
                            rFlame((uint8_t)idx, &fb),
                            "GetPositionOfPossibleFlame empty slot");
            c.expectMem(&fa, &fb, sizeof(Vec3), "flame empty position");
        }
    }
    for (int i = 0; i < 110; ++i) {
        Vec3 origin{c.frand(-100, 100), c.frand(-100, 100),
                    c.frand(-100, 100)};
        Vec3 target{c.frand(-100, 100), c.frand(-100, 100),
                    c.frand(-100, 100)};
        if (i % 17 == 0) target = origin; // zero velocity normalise
        int type = c.irand(0, 79);
        unsigned seedv = (unsigned)(1000 + i);
        std::srand(seedv);
        bool ra = oAddShot(fakeOwner, type, origin, target);
        std::srand(seedv);
        bool rb = rAddShot(fakeOwner, type, origin, target);
        c.expectEq<int>(ra, rb, "AddShot sequence");
    }
    oShotShut(); rShotShut();
    oShotInit(); rShotInit();
    {
        Vec3 fa, fb;
        fillSentinel(&fa, sizeof fa); fillSentinel(&fb, sizeof fb);
        c.expectEq<int>(oFlame(0, &fa), rFlame(0, &fb),
                        "flame after re-Initialise");
        c.expectMem(&fa, &fb, sizeof(Vec3), "flame pos after re-init");
    }
}

// ---- CAcquaintance / CPedType / CPedStats ---------------------------
DT_TEST(ped2, ped_acquaintance_type_stats,
        "_ZN13CAcquaintance16SetAcquaintancesEij",
        "_ZNK13CAcquaintance16GetAcquaintancesEi",
        "_ZN13CAcquaintance17SetAsAcquaintanceEij",
        "_ZN13CAcquaintance19ClearAsAcquaintanceEij",
        "_ZN13CAcquaintance18ClearAcquaintancesEi",
        "_ZN8CPedType11FindPedTypeEPc",
        "_ZN8CPedType10GetPedFlagEi",
        "_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi",
        "_ZN8CPedType23GetPedTypeAcquaintancesEi",
        "_ZN8CPedType23GetPedTypeAcquaintancesEii",
        "_ZN8CPedType24SetPedTypeAsAcquaintanceEiij",
        "_ZN8CPedType26ClearPedTypeAsAcquaintanceEiij",
        "_ZN8CPedType25ClearPedTypeAcquaintancesEii",
        "_ZN9CPedStats14GetPedStatInfoEPc",
        "_ZN9CPedStats14GetPedStatTypeEPc",
        "_ZN9CPedStats20FindIndexWithPedStatEPS_") {
    using SetAcqFn = void (*)(void*, int, uint32_t);
    using GetAcqFn = uint32_t (*)(void*, int);
    using ClearAcqFn = void (*)(void*, int);
    using FindTypeFn = int (*)(char*);
    using FlagFn = uint32_t (*)(int);
    using BoolIntFn = bool (*)(int);
    using GetTypeAcqFn = void* (*)(int);
    using GetTypeAcq2Fn = uint32_t (*)(int, int);
    using SetTypeAcqFn = void (*)(int, int, uint32_t);
    using ClearTypeAcqFn = void (*)(int, int);
    using StatInfoFn = void* (*)(char*);
    using StatTypeFn = int (*)(char*);
    using FindIndexFn = int (*)(void*);
    SetAcqFn oSetAcq, rSetAcq, oSetAs, rSetAs, oClearAs, rClearAs;
    GetAcqFn oGetAcq, rGetAcq;
    ClearAcqFn oClearAcq, rClearAcq;
    FindTypeFn oFindType, rFindType;
    FlagFn oFlag, rFlag;
    BoolIntFn oPolice, rPolice;
    GetTypeAcqFn oGetTA, rGetTA;
    GetTypeAcq2Fn oGetTA2, rGetTA2;
    SetTypeAcqFn oSetTA, rSetTA, oClearTA, rClearTA;
    ClearTypeAcqFn oClearTAs, rClearTAs;
    StatInfoFn oStatInfo, rStatInfo;
    StatTypeFn oStatType, rStatType;
    FindIndexFn oFindIdx, rFindIdx;
    unsigned char **oApTypes, **rApTypes, **oApStats, **rApStats;
    if (!c.pair("_ZN13CAcquaintance16SetAcquaintancesEij", oSetAcq, rSetAcq)) return;
    if (!c.pair("_ZNK13CAcquaintance16GetAcquaintancesEi", oGetAcq, rGetAcq)) return;
    if (!c.pair("_ZN13CAcquaintance17SetAsAcquaintanceEij", oSetAs, rSetAs)) return;
    if (!c.pair("_ZN13CAcquaintance19ClearAsAcquaintanceEij", oClearAs, rClearAs)) return;
    if (!c.pair("_ZN13CAcquaintance18ClearAcquaintancesEi", oClearAcq, rClearAcq)) return;
    if (!c.pair("_ZN8CPedType11FindPedTypeEPc", oFindType, rFindType)) return;
    if (!c.pair("_ZN8CPedType10GetPedFlagEi", oFlag, rFlag)) return;
    if (!c.pair("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi", oPolice, rPolice)) return;
    if (!c.pair("_ZN8CPedType23GetPedTypeAcquaintancesEi", oGetTA, rGetTA)) return;
    if (!c.pair("_ZN8CPedType23GetPedTypeAcquaintancesEii", oGetTA2, rGetTA2)) return;
    if (!c.pair("_ZN8CPedType24SetPedTypeAsAcquaintanceEiij", oSetTA, rSetTA)) return;
    if (!c.pair("_ZN8CPedType26ClearPedTypeAsAcquaintanceEiij", oClearTA, rClearTA)) return;
    if (!c.pair("_ZN8CPedType25ClearPedTypeAcquaintancesEii", oClearTAs, rClearTAs)) return;
    if (!c.pair("_ZN9CPedStats14GetPedStatInfoEPc", oStatInfo, rStatInfo)) return;
    if (!c.pair("_ZN9CPedStats14GetPedStatTypeEPc", oStatType, rStatType)) return;
    if (!c.pair("_ZN9CPedStats20FindIndexWithPedStatEPS_", oFindIdx, rFindIdx)) return;
    if (!pairData(c, "_ZN8CPedType13ms_apPedTypesE", oApTypes, rApTypes)) return;
    if (!pairData(c, "_ZN9CPedStats13ms_apPedStatsE", oApStats, rApStats)) return;

    // CAcquaintance in a padded buffer: slot index is unchecked, so
    // slots -2..7 land inside the padding on both sides.
    alignas(8) unsigned char padA[0x40], padB[0x40];
    auto* acqA = padA + 0x10;
    auto* acqB = padB + 0x10;
    auto seedAcq = [&]() {
        fillPattern(padA, sizeof padA, 0xAC9u);
        fillPattern(padB, sizeof padB, 0xAC9u);
    };
    for (int slot = -2; slot <= 7; ++slot) {
        seedAcq();
        c.expectEq<uint32_t>(oGetAcq(acqA, slot), rGetAcq(acqB, slot),
                             "GetAcquaintances slot sweep");
        oSetAcq(acqA, slot, 0xDEADBEEFu);
        rSetAcq(acqB, slot, 0xDEADBEEFu);
        c.expectMem(padA, padB, sizeof padA, "SetAcquaintances slot sweep");
        oClearAcq(acqA, slot); rClearAcq(acqB, slot);
        c.expectMem(padA, padB, sizeof padA, "ClearAcquaintances slot sweep");
    }
    for (int i = 0; i < 1200; ++i) {
        seedAcq();
        // Randomise the 5 real slots so SetAs overlap paths trigger.
        for (int s = 0; s < 5; ++s) {
            uint32_t v = (uint32_t)c.irand(0, 0xFFFF);
            put<uint32_t>(acqA, s * 4, v);
            put<uint32_t>(acqB, s * 4, v);
        }
        int slot = c.irand(0, 4);
        uint32_t bits = (uint32_t)c.irand(0, 0xFFFF);
        int op = c.irand(0, 3);
        if (op == 0) { oSetAs(acqA, slot, bits); rSetAs(acqB, slot, bits); }
        else if (op == 1) { oClearAs(acqA, slot, bits); rClearAs(acqB, slot, bits); }
        else if (op == 2) { oSetAcq(acqA, slot, bits); rSetAcq(acqB, slot, bits); }
        else { oClearAcq(acqA, slot); rClearAcq(acqB, slot); }
        c.expectMem(padA, padB, sizeof padA, "CAcquaintance random op");
        c.expectEq<uint32_t>(oGetAcq(acqA, slot), rGetAcq(acqB, slot),
                             "GetAcquaintances random");
    }

    // FindPedType / GetPedFlag / PoliceDontCare: name table + masks.
    const char* names[] = {"PLAYER1", "PLAYER2", "PLAYER_NETWORK",
                           "PLAYER_UNUSED", "CIVMALE", "CIVFEMALE",
                           "COP", "GANG1", "GANG10", "DEALER", "MEDIC",
                           "FIRE", "CRIMINAL", "BUM", "PROSTITUTE",
                           "SPECIAL", "MISSION1", "MISSION8", "player1",
                           "Cop", "", "UNKNOWN", "PLAYER", "GANG11",
                           "CIVMALE ", " CIVMALE"};
    for (const char* n : names) {
        char buf[32];
        std::strncpy(buf, n, sizeof buf - 1);
        buf[sizeof buf - 1] = 0;
        c.expectEq<int>(oFindType(buf), rFindType(buf), "FindPedType names");
    }
    for (int type = -40; type <= 80; ++type) {
        c.expectEq<uint32_t>(oFlag(type), rFlag(type), "GetPedFlag sweep");
        c.expectEq<int>(oPolice(type), rPolice(type),
                        "PoliceDontCare sweep");
    }
    for (int type : {INT32_MIN, -32, -31, 31, 32, 33, INT32_MAX}) {
        c.expectEq<uint32_t>(oFlag(type), rFlag(type), "GetPedFlag extreme");
        c.expectEq<int>(oPolice(type), rPolice(type),
                        "PoliceDontCare extreme");
    }

    // Seed ms_apPedTypes -> 32 CAcquaintance (0x14 each).
    alignas(8) unsigned char typesA[32 * 0x14], typesB[32 * 0x14];
    fillPattern(typesA, sizeof typesA, 0x7A9Eu);
    fillPattern(typesB, sizeof typesB, 0x7A9Eu);
    *oApTypes = typesA;
    *rApTypes = typesB;
    for (int type = 0; type < 32; ++type) {
        void* pa = oGetTA(type);
        void* pb = rGetTA(type);
        c.expectEq<long long>((char*)pa - (char*)typesA,
                              (char*)pb - (char*)typesB,
                              "GetPedTypeAcquaintances offset");
        c.expectMem(pa, pb, 0x14, "GetPedTypeAcquaintances content");
        for (int slot = 0; slot < 5; ++slot)
            c.expectEq<uint32_t>(oGetTA2(slot, type), rGetTA2(slot, type),
                                 "GetPedTypeAcquaintances(slot,type)");
    }
    for (int i = 0; i < 800; ++i) {
        int slot = c.irand(0, 4);
        int type = c.irand(0, 31);
        uint32_t bits = (uint32_t)c.irand(0, 0xFFFF);
        int op = c.irand(0, 2);
        if (op == 0) { oSetTA(slot, type, bits); rSetTA(slot, type, bits); }
        else if (op == 1) { oClearTA(slot, type, bits); rClearTA(slot, type, bits); }
        else { oClearTAs(slot, type); rClearTAs(slot, type); }
        c.expectMem(typesA, typesB, sizeof typesA,
                    "CPedType acquaintance mutators random");
    }

    // Seed ms_apPedStats -> 43 CPedStats (0x34 each), names STAT_i
    // with a duplicate and an empty name.
    alignas(8) unsigned char statsA[43 * 0x34], statsB[43 * 0x34];
    fillPattern(statsA, sizeof statsA, 0x57A7u);
    fillPattern(statsB, sizeof statsB, 0x57A7u);
    for (int i = 0; i < 43; ++i) {
        char name[24] = {};
        if (i == 10) std::strcpy(name, "STAT_3"); // duplicate
        else if (i != 20) std::snprintf(name, sizeof name, "STAT_%d", i);
        // i == 20 keeps the empty name.
        std::memcpy(statsA + i * 0x34 + 4, name, 24);
        std::memcpy(statsB + i * 0x34 + 4, name, 24);
        put<int32_t>(statsA + i * 0x34, 0, i);
        put<int32_t>(statsB + i * 0x34, 0, i);
    }
    *oApStats = statsA;
    *rApStats = statsB;
    const char* queries[] = {"STAT_0", "STAT_3", "STAT_10", "STAT_20",
                             "STAT_42", "STAT_43", "", "stat_3",
                             "STAT_", "STAT_3 ", "UNKNOWN"};
    for (const char* q : queries) {
        char buf[32];
        std::strncpy(buf, q, sizeof buf - 1);
        buf[sizeof buf - 1] = 0;
        void* pa = oStatInfo(buf);
        void* pb = rStatInfo(buf);
        long long da = pa ? (char*)pa - (char*)statsA : -1;
        long long db = pb ? (char*)pb - (char*)statsB : -1;
        c.expectEq<long long>(da, db, "GetPedStatInfo offset");
        c.expectEq<int>(oStatType(buf), rStatType(buf), "GetPedStatType");
    }
    for (int i = 0; i <= 43; ++i) {
        c.expectEq<int>(oFindIdx(statsA + i * 0x34),
                        rFindIdx(statsB + i * 0x34),
                        "FindIndexWithPedStat exact");
        if (i < 43)
            c.expectEq<int>(oFindIdx(statsA + i * 0x34 + 4),
                            rFindIdx(statsB + i * 0x34 + 4),
                            "FindIndexWithPedStat misaligned");
    }
    c.expectEq<int>(oFindIdx(nullptr), rFindIdx(nullptr),
                    "FindIndexWithPedStat null");
}

// ---- CPedClothesDesc / CClothes dependency / CGangs -----------------
DT_TEST(ped2, ped_clothes_gangs,
        "_ZN15CPedClothesDescC1Ev",
        "_ZN15CPedClothesDescC2Ev",
        "_ZN15CPedClothesDesc10InitialiseEv",
        "_ZN15CPedClothesDesc8SetModelEji",
        "_ZN15CPedClothesDesc8SetModelEPKci",
        "_ZN15CPedClothesDesc18SetTextureAndModelEjji",
        "_ZN15CPedClothesDesc18SetTextureAndModelEPKcS1_i",
        "_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv",
        "_ZN15CPedClothesDesc20HasVisibleNewHairCutEi",
        "_ZN15CPedClothesDesc16HasVisibleTattooEv",
        "_ZN8CClothes20GetTextureDependencyEi",
        "_ZN8CClothes19GetDependentTextureEi",
        "_ZN9CGangInfoC1Ev",
        "_ZN9CGangInfoC2Ev",
        "_ZN9CGangInfoD1Ev",
        "_ZN9CGangInfoD2Ev",
        "_ZN6CGangs10InitialiseEv",
        "_ZN6CGangs14SetGangWeaponsEsiii",
        "_ZN6CGangs23SetGangPedModelOverrideEsa",
        "_ZN6CGangs27SetWillAttackPlayerWithCopsE8ePedTypeb",
        "_ZN6CGangs27GetWillAttackPlayerWithCopsE8ePedType") {
    using ThisFn = void (*)(void*);
    using SetModelUF = void (*)(void*, uint32_t, int);
    using SetModelCF = void (*)(void*, const char*, int);
    using SetTexUF = void (*)(void*, uint32_t, uint32_t, int);
    using SetTexCF = void (*)(void*, const char*, const char*, int);
    using BoolThisFn = bool (*)(void*);
    using BoolIntThisFn = bool (*)(void*, int);
    using IntIntFn = int (*)(int);
    using VoidFn = void (*)();
    using SetWeaponsFn = void (*)(int16_t, int, int, int);
    using SetOverrideFn = void (*)(int16_t, int8_t);
    using SetCopsFn = void (*)(int, bool);
    ThisFn oC1, rC1, oC2, rC2, oInit, rInit, oGangC1, rGangC1,
        oGangC2, rGangC2, oGangD1, rGangD1, oGangD2, rGangD2;
    SetModelUF oSetModelU, rSetModelU;
    SetModelCF oSetModelC, rSetModelC;
    SetTexUF oSetTexU, rSetTexU;
    SetTexCF oSetTexC, rSetTexC;
    BoolThisFn oBalaclava, rBalaclava, oTattoo, rTattoo;
    BoolIntThisFn oHair, rHair;
    IntIntFn oTexDep, rTexDep, oDepTex, rDepTex, oGetCops, rGetCops;
    VoidFn oGangsInit, rGangsInit;
    SetWeaponsFn oSetWeapons, rSetWeapons;
    SetOverrideFn oSetOverride, rSetOverride;
    SetCopsFn oSetCops, rSetCops;
    unsigned char *oGang, *rGang;
    uint8_t *oCops, *rCops;
    if (!c.pair("_ZN15CPedClothesDescC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN15CPedClothesDescC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN15CPedClothesDesc10InitialiseEv", oInit, rInit)) return;
    if (!c.pair("_ZN15CPedClothesDesc8SetModelEji", oSetModelU, rSetModelU)) return;
    if (!c.pair("_ZN15CPedClothesDesc8SetModelEPKci", oSetModelC, rSetModelC)) return;
    if (!c.pair("_ZN15CPedClothesDesc18SetTextureAndModelEjji", oSetTexU, rSetTexU)) return;
    if (!c.pair("_ZN15CPedClothesDesc18SetTextureAndModelEPKcS1_i", oSetTexC, rSetTexC)) return;
    if (!c.pair("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv", oBalaclava, rBalaclava)) return;
    if (!c.pair("_ZN15CPedClothesDesc20HasVisibleNewHairCutEi", oHair, rHair)) return;
    if (!c.pair("_ZN15CPedClothesDesc16HasVisibleTattooEv", oTattoo, rTattoo)) return;
    if (!c.pair("_ZN8CClothes20GetTextureDependencyEi", oTexDep, rTexDep)) return;
    if (!c.pair("_ZN8CClothes19GetDependentTextureEi", oDepTex, rDepTex)) return;
    if (!c.pair("_ZN9CGangInfoC1Ev", oGangC1, rGangC1)) return;
    if (!c.pair("_ZN9CGangInfoC2Ev", oGangC2, rGangC2)) return;
    if (!c.pair("_ZN9CGangInfoD1Ev", oGangD1, rGangD1)) return;
    if (!c.pair("_ZN9CGangInfoD2Ev", oGangD2, rGangD2)) return;
    if (!c.pair("_ZN6CGangs10InitialiseEv", oGangsInit, rGangsInit)) return;
    if (!c.pair("_ZN6CGangs14SetGangWeaponsEsiii", oSetWeapons, rSetWeapons)) return;
    if (!c.pair("_ZN6CGangs23SetGangPedModelOverrideEsa", oSetOverride, rSetOverride)) return;
    if (!c.pair("_ZN6CGangs27SetWillAttackPlayerWithCopsE8ePedTypeb", oSetCops, rSetCops)) return;
    if (!c.pair("_ZN6CGangs27GetWillAttackPlayerWithCopsE8ePedType", oGetCops, rGetCops)) return;
    if (!pairData(c, "_ZN6CGangs4GangE", oGang, rGang)) return;
    if (!pairData(c, "_ZN6CGangs18GangAttackWithCopsE", oCops, rCops)) return;

    for (int part = -10; part <= 30; ++part) {
        c.expectEq<int>(oTexDep(part), rTexDep(part),
                        "GetTextureDependency sweep");
        c.expectEq<int>(oDepTex(part), rDepTex(part),
                        "GetDependentTexture sweep");
    }

    // CPedClothesDesc 0x78 in padded buffers (part index unchecked
    // past the arrays: models part <= 12, texture part <= 20 write
    // into the padding / fatStat identically on both sides).
    alignas(8) unsigned char padA[0xC0], padB[0xC0];
    auto* descA = padA + 0x20;
    auto* descB = padB + 0x20;
    auto seedDesc = [&]() {
        fillPattern(padA, sizeof padA, 0xC107u);
        fillPattern(padB, sizeof padB, 0xC107u);
    };
    for (int trial = 0; trial < 3; ++trial) {
        seedDesc();
        if (trial == 0) { oC1(descA); rC1(descB); }
        else if (trial == 1) { oC2(descA); rC2(descB); }
        else { oInit(descA); rInit(descB); }
        c.expectMem(padA, padB, sizeof padA, "CPedClothesDesc ctor/init");
    }
    const char* names[] = {"balaclava", "BALACLAVA", "head", "hat",
                           "afro", "torso", "", "player_torso", nullptr};
    for (int part = -1; part <= 12; ++part) {
        seedDesc();
        oSetModelU(descA, 0x12345678u, part);
        rSetModelU(descB, 0x12345678u, part);
        c.expectMem(padA, padB, sizeof padA, "SetModel(uint) part sweep");
        for (const char* n : names) {
            seedDesc();
            oSetModelC(descA, n, part);
            rSetModelC(descB, n, part);
            c.expectMem(padA, padB, sizeof padA, "SetModel(char*) sweep");
        }
    }
    for (int part = -1; part <= 20; ++part) {
        seedDesc();
        oSetTexU(descA, 0xABCDEF01u, 0x10203040u, part);
        rSetTexU(descB, 0xABCDEF01u, 0x10203040u, part);
        c.expectMem(padA, padB, sizeof padA,
                    "SetTextureAndModel(uint) part sweep");
        for (const char* n : names) {
            seedDesc();
            oSetTexC(descA, n, "modelname", part);
            rSetTexC(descB, n, "modelname", part);
            c.expectMem(padA, padB, sizeof padA,
                        "SetTextureAndModel(char*) sweep");
            seedDesc();
            oSetTexC(descA, "texturename", n, part);
            rSetTexC(descB, "texturename", n, part);
            c.expectMem(padA, padB, sizeof padA,
                        "SetTextureAndModel(char*) model sweep");
        }
    }
    // Visibility predicates over seeded key arrays.
    for (int i = 0; i < 800; ++i) {
        seedDesc();
        for (int k = 0; k < 10; ++k) {
            uint32_t v = c.irand(0, 3) == 0
                             ? 0u
                             : (uint32_t)c.irand(0, INT32_MAX);
            put<uint32_t>(descA, k * 4, v);
            put<uint32_t>(descB, k * 4, v);
        }
        for (int k = 0; k < 18; ++k) {
            uint32_t v = c.irand(0, 3) == 0
                             ? 0u
                             : (uint32_t)c.irand(0, INT32_MAX);
            put<uint32_t>(descA, 0x28 + k * 4, v);
            put<uint32_t>(descB, 0x28 + k * 4, v);
        }
        // Sometimes install the real balaclava/head keys via SetModel.
        if (i % 4 == 0) {
            oSetModelC(descA, "balaclava", 9);
            rSetModelC(descB, "balaclava", 9);
        }
        if (i % 5 == 0) {
            oSetModelC(descA, "head", 0);
            rSetModelC(descB, "head", 0);
        }
        c.expectEq<int>(oBalaclava(descA), rBalaclava(descB),
                        "GetIsWearingBalaclava random");
        c.expectEq<int>(oTattoo(descA), rTattoo(descB),
                        "HasVisibleTattoo random");
        for (int arg = -2; arg <= 6; ++arg)
            c.expectEq<int>(oHair(descA, arg), rHair(descB, arg),
                            "HasVisibleNewHairCut sweep");
    }

    // CGangInfo ctor/dtor (padding sentinel must survive).
    for (int trial = 0; trial < 2; ++trial) {
        alignas(8) unsigned char a[0x10], b[0x10];
        fillPattern(a, sizeof a, 0x6A46u);
        fillPattern(b, sizeof b, 0x6A46u);
        if (trial == 0) { oGangC1(a); rGangC1(b); }
        else { oGangC2(a); rGangC2(b); }
        c.expectMem(a, b, sizeof a, "CGangInfo ctor");
        if (trial == 0) { oGangD1(a); rGangD1(b); }
        else { oGangD2(a); rGangD2(b); }
        c.expectMem(a, b, sizeof a, "CGangInfo dtor");
    }
    // CGangs statics seeded identically (rev ctor neutered).
    const size_t kGangBytes = 10 * 0x10;
    auto seedGangs = [&]() {
        fillPattern(oGang, kGangBytes, 0x6A46u);
        fillPattern(rGang, kGangBytes, 0x6A46u);
        fillPattern(oCops, 10, 0xC095u);
        fillPattern(rCops, 10, 0xC095u);
    };
    auto cmpGangs = [&](const char* what) {
        c.expectMem(oGang, rGang, kGangBytes, what);
        c.expectMem(oCops, rCops, 10, what);
    };
    seedGangs();
    oGangsInit(); rGangsInit();
    cmpGangs("CGangs::Initialise (gangs 3/8/9 quirk)");
    for (int i = 0; i < 600; ++i) {
        int gang = c.irand(-3, 12);
        int op = c.irand(0, 2);
        if (op == 0) {
            int w1 = c.irand(-5, 50), w2 = c.irand(-5, 50),
                w3 = c.irand(-5, 50);
            oSetWeapons((int16_t)gang, w1, w2, w3);
            rSetWeapons((int16_t)gang, w1, w2, w3);
        } else if (op == 1) {
            int8_t model = (int8_t)c.irand(-128, 127);
            oSetOverride((int16_t)gang, model);
            rSetOverride((int16_t)gang, model);
        } else {
            int type = c.irand(-5, 40);
            bool attack = c.irand(0, 1) != 0;
            oSetCops(type, attack);
            rSetCops(type, attack);
        }
        cmpGangs("CGangs mutators random");
        if (std::memcmp(oGang, rGang, kGangBytes) != 0 ||
            std::memcmp(oCops, rCops, 10) != 0)
            seedGangs();
    }
    for (int type = -5; type <= 40; ++type)
        c.expectEq<int>(oGetCops(type), rGetCops(type),
                        "GetWillAttackPlayerWithCops sweep");
}

// ---- CPedGroupMembership queries / CPedAttractor queue math ---------
DT_TEST(ped2, ped_group_attractor,
        "_ZN19CPedGroupMembershipC1Ev",
        "_ZN19CPedGroupMembershipC2Ev",
        "_ZNK19CPedGroupMembership9GetLeaderEv",
        "_ZNK19CPedGroupMembership9GetMemberEi",
        "_ZNK19CPedGroupMembership8IsLeaderEPK4CPed",
        "_ZNK19CPedGroupMembership8IsMemberEPK4CPed",
        "_ZNK19CPedGroupMembership10IsFollowerEPK4CPed",
        "_ZNK19CPedGroupMembership12CountMembersEv",
        "_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv",
        "_ZN19CPedGroupMembership21GetObjectForPedToHoldEv",
        "_ZNK13CPedAttractor15ComputeFreeSlotEv",
        "_ZNK13CPedAttractor21GetNoOfRegisteredPedsEv",
        "_ZNK13CPedAttractor19IsRegisteredWithPedEPK4CPed",
        "_ZNK13CPedAttractor12GetQueueSlotEPK4CPed",
        "_ZNK13CPedAttractor14GetHeadOfQueueEv",
        "_ZNK13CPedAttractor14GetTailOfQueueEv",
        "_ZNK13CPedAttractor15IsAtHeadOfQueueEP4CPed",
        "_ZNK13CPedAttractor18ComputeAttractTimeEibRf",
        "_ZNK13CPedAttractor17ComputeAttractPosEiR7CVector",
        "_ZNK13CPedAttractor15ComputeDeltaPosEv",
        "_ZNK13CPedAttractor21ComputeAttractHeadingEiRf",
        "_ZNK13CPedAttractor19ComputeDeltaHeadingEv") {
    using ThisFn = void (*)(void*);
    using PtrThisFn = void* (*)(void*);
    using MemberFn = void* (*)(void*, int);
    using IsFn = bool (*)(void*, void*);
    using CountFn = int (*)(void*);
    using ObjectFn = int (*)(void*);
    using TimeFn = void (*)(void*, int, bool, float*);
    using PosFn = void (*)(void*, int, Vec3*);
    using DeltaFn = float (*)(void*);
    using HeadingFn = void (*)(void*, int, float*);
    ThisFn oC1, rC1, oC2, rC2;
    PtrThisFn oLeader, rLeader, oHead, rHead, oTail, rTail;
    MemberFn oMember, rMember;
    IsFn oIsLeader, rIsLeader, oIsMember, rIsMember, oIsFollower,
        rIsFollower, oIsReg, rIsReg, oIsHead, rIsHead;
    CountFn oCount, rCount, oCountEx, rCountEx, oFreeSlot, rFreeSlot,
        oNoReg, rNoReg;
    ObjectFn oObject, rObject;
    int (*oQueueSlot)(void*, void*);
    int (*rQueueSlot)(void*, void*);
    TimeFn oTime, rTime;
    PosFn oPos, rPos;
    DeltaFn oDeltaPos, rDeltaPos, oDeltaHead, rDeltaHead;
    HeadingFn oHeading, rHeading;
    if (!c.pair("_ZN19CPedGroupMembershipC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN19CPedGroupMembershipC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZNK19CPedGroupMembership9GetLeaderEv", oLeader, rLeader)) return;
    if (!c.pair("_ZNK19CPedGroupMembership9GetMemberEi", oMember, rMember)) return;
    if (!c.pair("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed", oIsLeader, rIsLeader)) return;
    if (!c.pair("_ZNK19CPedGroupMembership8IsMemberEPK4CPed", oIsMember, rIsMember)) return;
    if (!c.pair("_ZNK19CPedGroupMembership10IsFollowerEPK4CPed", oIsFollower, rIsFollower)) return;
    if (!c.pair("_ZNK19CPedGroupMembership12CountMembersEv", oCount, rCount)) return;
    if (!c.pair("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv", oCountEx, rCountEx)) return;
    if (!c.pair("_ZN19CPedGroupMembership21GetObjectForPedToHoldEv", oObject, rObject)) return;
    if (!c.pair("_ZNK13CPedAttractor15ComputeFreeSlotEv", oFreeSlot, rFreeSlot)) return;
    if (!c.pair("_ZNK13CPedAttractor21GetNoOfRegisteredPedsEv", oNoReg, rNoReg)) return;
    if (!c.pair("_ZNK13CPedAttractor19IsRegisteredWithPedEPK4CPed", oIsReg, rIsReg)) return;
    if (!c.pair("_ZNK13CPedAttractor12GetQueueSlotEPK4CPed", oQueueSlot, rQueueSlot)) return;
    if (!c.pair("_ZNK13CPedAttractor14GetHeadOfQueueEv", oHead, rHead)) return;
    if (!c.pair("_ZNK13CPedAttractor14GetTailOfQueueEv", oTail, rTail)) return;
    if (!c.pair("_ZNK13CPedAttractor15IsAtHeadOfQueueEP4CPed", oIsHead, rIsHead)) return;
    if (!c.pair("_ZNK13CPedAttractor18ComputeAttractTimeEibRf", oTime, rTime)) return;
    if (!c.pair("_ZNK13CPedAttractor17ComputeAttractPosEiR7CVector", oPos, rPos)) return;
    if (!c.pair("_ZNK13CPedAttractor15ComputeDeltaPosEv", oDeltaPos, rDeltaPos)) return;
    if (!c.pair("_ZNK13CPedAttractor21ComputeAttractHeadingEiRf", oHeading, rHeading)) return;
    if (!c.pair("_ZNK13CPedAttractor19ComputeDeltaHeadingEv", oDeltaHead, rDeltaHead)) return;

    // Fake ped identities: same addresses handed to both sides.
    alignas(8) unsigned char fakePeds[10][0x40];
    auto pedPtr = [&](int i) -> void* {
        return i < 0 ? nullptr : (void*)fakePeds[i];
    };
    // Membership 0x50: group 0x00 (ctor leaves it), members 0x08
    // (leader [7]), maxSeparation 0x48.
    alignas(8) unsigned char memA[0x50], memB[0x50];
    for (int trial = 0; trial < 2; ++trial) {
        fillPattern(memA, sizeof memA, 0x9E9Bu);
        fillPattern(memB, sizeof memB, 0x9E9Bu);
        if (trial == 0) { oC1(memA); rC1(memB); }
        else { oC2(memA); rC2(memB); }
        c.expectMem(memA, memB, sizeof memA,
                    "CPedGroupMembership ctor (group sentinel kept)");
    }
    for (int iter = 0; iter < 500; ++iter) {
        fillPattern(memA, sizeof memA, 0x9E9Bu);
        fillPattern(memB, sizeof memB, 0x9E9Bu);
        oC1(memA); rC1(memB);
        for (int slot = 0; slot < 8; ++slot) {
            int who = c.irand(-1, 9);
            if (who >= 0 && c.irand(0, 2) == 0) who = slot; // duplicates
            put<void*>(memA, 0x08 + slot * 8, pedPtr(who));
            put<void*>(memB, 0x08 + slot * 8, pedPtr(who));
        }
        c.expectEq<long long>((long long)(uintptr_t)oLeader(memA),
                              (long long)(uintptr_t)rLeader(memB),
                              "GetLeader random");
        for (int slot = -2; slot <= 9; ++slot) {
            // GetMember index unchecked: padded object below covers
            // -2..9 via the pattern-filled neighbours.
            alignas(8) unsigned char bigA[0x80], bigB[0x80];
            fillPattern(bigA, sizeof bigA, 0xB16u);
            fillPattern(bigB, sizeof bigB, 0xB16u);
            std::memcpy(bigA + 0x18, memA, sizeof memA);
            std::memcpy(bigB + 0x18, memB, sizeof memB);
            long long da = (char*)oMember(bigA + 0x18, slot) -
                           (char*)fakePeds;
            long long db = (char*)rMember(bigB + 0x18, slot) -
                           (char*)fakePeds;
            // Pattern neighbours read as wild pointers: compare the
            // raw values relative to the object instead.
            void* pa = oMember(bigA + 0x18, slot);
            void* pb = rMember(bigB + 0x18, slot);
            (void)da; (void)db;
            c.check((pa == pb) ||
                        ((char*)pa - (char*)bigA == (char*)pb - (char*)bigB),
                    "GetMember slot sweep");
        }
        for (int who = -1; who < 10; ++who) {
            c.expectEq<int>(oIsLeader(memA, pedPtr(who)),
                            rIsLeader(memB, pedPtr(who)), "IsLeader");
            c.expectEq<int>(oIsMember(memA, pedPtr(who)),
                            rIsMember(memB, pedPtr(who)), "IsMember");
            c.expectEq<int>(oIsFollower(memA, pedPtr(who)),
                            rIsFollower(memB, pedPtr(who)), "IsFollower");
        }
        c.expectEq<int>(oCount(memA), rCount(memB), "CountMembers");
        c.expectEq<int>(oCountEx(memA), rCountEx(memB),
                        "CountMembersExcludingLeader");
        unsigned seedv = (unsigned)(7000 + iter);
        std::srand(seedv);
        int oa = oObject(memA);
        std::srand(seedv);
        int ob = rObject(memB);
        c.expectEq<int>(oa, ob, "GetObjectForPedToHold srand-sync");
    }

    // Attractor 0xD0 hand-built; SArray {alloced, entries, data}.
    alignas(8) unsigned char attA[0xD0], attB[0xD0];
    void* attractArr[8];
    void* arrivedArr[8];
    auto buildAttractor = [&](int nAttract, int nArrived, bool effect,
                              float spacing, float deltaPos,
                              float deltaHeading) {
        for (int i = 0; i < 8; ++i) {
            attractArr[i] = pedPtr(i % 10);
            arrivedArr[i] = pedPtr((i + 3) % 10);
        }
        for (unsigned char* att : {attA, attB}) {
            fillPattern(att, 0xD0, 0xA77Au);
            put<void*>(att, 0x00, nullptr); // vptr unused by queries
            put<void*>(att, 0x08,
                       effect ? (void*)fakePeds[9] : nullptr);
            put<void*>(att, 0x10, nullptr); // entity
            put<uint32_t>(att, 0x18, 8);
            put<uint32_t>(att, 0x1C, (uint32_t)nAttract);
            put<void*>(att, 0x20, attractArr);
            put<uint32_t>(att, 0x28, 8);
            put<uint32_t>(att, 0x2C, (uint32_t)nArrived);
            put<void*>(att, 0x30, arrivedArr);
            put<uint32_t>(att, 0x38, 0);
            put<uint32_t>(att, 0x3C, 0);
            put<void*>(att, 0x40, nullptr);
            put<int32_t>(att, 0x48, 6);
            put<float>(att, 0x4C, spacing);
            put<float>(att, 0x50, 12.5f); // achieveQueueTime
            put<float>(att, 0x54, 3.25f); // shuffleTime
            put<float>(att, 0x60, deltaPos);
            put<float>(att, 0x64, deltaHeading);
            put<Vec3>(att, 0x68, Vec3{100.f, 200.f, 10.f});
            put<Vec3>(att, 0x74, Vec3{0.6f, 0.8f, 0.f});
            put<Vec3>(att, 0x80, Vec3{-0.8f, 0.6f, 0.f});
        }
    };
    for (int nAttract = 0; nAttract <= 5; ++nAttract)
        for (int nArrived = 0; nArrived <= 5; ++nArrived) {
            buildAttractor(nAttract, nArrived, true, 1.5f, 0.5f, 0.25f);
            c.expectEq<int>(oFreeSlot(attA), rFreeSlot(attB),
                            "ComputeFreeSlot");
            c.expectEq<int>(oNoReg(attA), rNoReg(attB),
                            "GetNoOfRegisteredPeds");
            c.expectEq<long long>((long long)(uintptr_t)oHead(attA),
                                  (long long)(uintptr_t)rHead(attB),
                                  "GetHeadOfQueue");
            c.expectEq<long long>((long long)(uintptr_t)oTail(attA),
                                  (long long)(uintptr_t)rTail(attB),
                                  "GetTailOfQueue");
            for (int who = -1; who < 10; ++who) {
                c.expectEq<int>(oIsReg(attA, pedPtr(who)),
                                rIsReg(attB, pedPtr(who)),
                                "IsRegisteredWithPed");
                c.expectEq<int>(oQueueSlot(attA, pedPtr(who)),
                                rQueueSlot(attB, pedPtr(who)),
                                "GetQueueSlot");
                // dataPtr[0] deref unconditional: array always set.
                c.expectEq<int>(oIsHead(attA, pedPtr(who)),
                                rIsHead(attB, pedPtr(who)),
                                "IsAtHeadOfQueue");
            }
        }
    for (int iter = 0; iter < 600; ++iter) {
        float spacing = c.frand(-3, 5);
        float dPos = c.frand(-2, 2);
        float dHead = c.frand(-1, 1);
        bool effect = c.irand(0, 3) != 0;
        buildAttractor(c.irand(0, 5), c.irand(0, 5), effect, spacing,
                       dPos, dHead);
        // Randomise queue/use dirs + position identically.
        Vec3 pos{c.frand(-500, 500), c.frand(-500, 500),
                 c.frand(-50, 100)};
        Vec3 qdir{c.frand(-1, 1), c.frand(-1, 1), c.frand(-0.5f, 0.5f)};
        Vec3 udir{c.frand(-1, 1), c.frand(-1, 1), c.frand(-0.5f, 0.5f)};
        for (unsigned char* att : {attA, attB}) {
            put<Vec3>(att, 0x68, pos);
            put<Vec3>(att, 0x74, qdir);
            put<Vec3>(att, 0x80, udir);
        }
        int slot = c.irand(-1, 8);
        for (bool shuffle : {false, true}) {
            float ta = -777.f, tb = -777.f;
            oTime(attA, slot, shuffle, &ta);
            rTime(attB, slot, shuffle, &tb);
            c.expectF32(ta, tb, "ComputeAttractTime");
        }
        unsigned seedv = (unsigned)(9000 + iter);
        Vec3 pa, pb;
        fillSentinel(&pa, sizeof pa); fillSentinel(&pb, sizeof pb);
        std::srand(seedv);
        oPos(attA, slot, &pa);
        std::srand(seedv);
        rPos(attB, slot, &pb);
        c.expectMem(&pa, &pb, sizeof(Vec3), "ComputeAttractPos srand-sync");
        float ha = -777.f, hb = -777.f;
        std::srand(seedv);
        oHeading(attA, slot, &ha);
        std::srand(seedv);
        rHeading(attB, slot, &hb);
        c.expectF32(ha, hb, "ComputeAttractHeading srand-sync");
        std::srand(seedv);
        float da = oDeltaPos(attA);
        std::srand(seedv);
        float db = rDeltaPos(attB);
        c.expectF32(da, db, "ComputeDeltaPos srand-sync");
        std::srand(seedv);
        da = oDeltaHead(attA);
        std::srand(seedv);
        db = rDeltaHead(attB);
        c.expectF32(da, db, "ComputeDeltaHeading srand-sync");
    }
}
