// Host tests for CHoldEffect (reversed, not device-verified).
// Stubs for symbols already reversed in the repo are weak;
// not-yet-reversed externals get strong inert stubs. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HoldEffect.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static int g_spriteCtorCount, g_spriteDtorCount;
static int g_setRenderStateCount, g_setTextureCount;
static char const* g_setTextureName;
static CSprite2d* g_setTextureSprite;
static int g_primCount, g_primType[8], g_primVerts[8];
static void* g_primPtr[8];
static int g_stateCount, g_stateId[8];
static void* g_stateValue[8];

// ---- weak stubs: already reversed ---------------------------------
// CSprite2d (Renderer/Sprite2d.cpp).
WEAK CSprite2d::CSprite2d() : mpTexture(nullptr) {
    g_spriteCtorCount++;
}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }
WEAK void CSprite2d::SetRenderState() { g_setRenderStateCount++; }
WEAK float CSprite2d::NearScreenZ;
WEAK float CSprite2d::RecipNearClip;
// CWidget::SetTextureStatic (HUD/Widget.cpp).
WEAK void stub_SetTextureStatic(CSprite2d& sprite, char* name)
    asm("_ZN7CWidget16SetTextureStaticER9CSprite2dPc");
WEAK void stub_SetTextureStatic(CSprite2d& sprite, char* name) {
    g_setTextureCount++;
    g_setTextureSprite = &sprite;
    g_setTextureName = name;
}

// ---- strong inert stubs: not yet reversed -------------------------
// CRGBA ctors/dtor (Renderer/color.cpp, unmapped).
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}
// RenderWare immediate mode (unmapped).
void stub_RwPrim(int type, void* verts, int count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexi");
void stub_RwPrim(int type, void* verts, int count) {
    if (g_primCount < 8) {
        g_primType[g_primCount] = type;
        g_primPtr[g_primCount] = verts;
        g_primVerts[g_primCount] = count;
    }
    g_primCount++;
}
int stub_RwState(int state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int stub_RwState(int state, void* value) {
    if (g_stateCount < 8) {
        g_stateId[g_stateCount] = state;
        g_stateValue[g_stateCount] = value;
    }
    g_stateCount++;
    return 0;
}

static void ResetDraw() {
    g_primCount = 0;
    g_stateCount = 0;
    g_setRenderStateCount = 0;
}

int main() {
    CSprite2d::NearScreenZ = 10.0f;
    CSprite2d::RecipNearClip = 0.25f;
    CHECK(CHoldEffect::m_pChainHead == nullptr);
    CHECK(CHoldEffect::m_pChainTail == nullptr);

    // Ctor: fields, default rect, chain append, texture load.
    CHoldEffect* a =
        new CHoldEffect("hud_ticks", false, CRGBA(1, 2, 3, 4),
                        false);
    CHECK(a->m_pPrev == nullptr && a->m_pNext == nullptr);
    CHECK(CHoldEffect::m_pChainHead == a);
    CHECK(CHoldEffect::m_pChainTail == a);
    CHECK_F(a->m_RectScreen.left, 1000000.0f);
    CHECK_F(a->m_RectScreen.top, -1000000.0f);
    CHECK_F(a->m_RectScreen.right, -1000000.0f);
    CHECK_F(a->m_RectScreen.bottom, 1000000.0f);
    CHECK_F(a->m_fProgress, 0.0f);
    CHECK(!a->m_bSquare && !a->m_bExplicitRender);
    CHECK(a->m_Color.r == 1 && a->m_Color.g == 2 &&
          a->m_Color.b == 3 && a->m_Color.a == 4);
    CHECK(g_spriteCtorCount == 1);
    CHECK(g_setTextureCount == 1);
    CHECK(g_setTextureSprite == &a->m_Sprite);
    CHECK(std::strcmp(g_setTextureName, "hud_ticks") == 0);

    // Null name: no texture load. Appends at tail.
    CHoldEffect* b =
        new CHoldEffect(nullptr, true, CRGBA(255, 0, 0, 64), true);
    CHoldEffect* c =
        new CHoldEffect(nullptr, false, CRGBA(0, 0, 0, 255),
                        false);
    CHECK(g_setTextureCount == 1);
    CHECK(b->m_bSquare && b->m_bExplicitRender);
    CHECK(CHoldEffect::m_pChainHead == a);
    CHECK(CHoldEffect::m_pChainTail == c);
    CHECK(a->m_pNext == b && b->m_pPrev == a);
    CHECK(b->m_pNext == c && c->m_pPrev == b);
    CHECK(c->m_pNext == nullptr);

    // UpdateAll walks and changes nothing.
    CHoldEffect::UpdateAll();
    CHECK(CHoldEffect::m_pChainHead == a &&
          CHoldEffect::m_pChainTail == c);

    // Dtor unlinks middle, then head, then tail/last.
    delete b;
    CHECK(a->m_pNext == c && c->m_pPrev == a);
    CHECK(CHoldEffect::m_pChainTail == c);
    CHECK(g_spriteDtorCount == 1);
    delete a;
    CHECK(CHoldEffect::m_pChainHead == c);
    CHECK(c->m_pPrev == nullptr);
    delete c;
    CHECK(CHoldEffect::m_pChainHead == nullptr);
    CHECK(CHoldEffect::m_pChainTail == nullptr);
    CHECK(g_spriteDtorCount == 3);

    // SetVertices: count < 1 writes nothing; fields per vertex.
    CHoldEffect e(nullptr, false, CRGBA(9, 8, 7, 6), false);
    e.maVertices[0].x = -123.0f;
    float pos[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    float uv[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    e.SetVertices(0, pos, uv, CRGBA(9, 8, 7, 6));
    e.SetVertices(-3, pos, uv, CRGBA(9, 8, 7, 6));
    CHECK_F(e.maVertices[0].x, -123.0f);
    e.SetVertices(2, pos, uv, CRGBA(9, 8, 7, 6));
    CHECK_F(e.maVertices[0].x, 1.0f);
    CHECK_F(e.maVertices[0].y, 2.0f);
    CHECK_F(e.maVertices[0].z, 11.0f); // NearScreenZ + 1
    CHECK_F(e.maVertices[0].rhw, 0.25f);
    CHECK(e.maVertices[0].r == 9 && e.maVertices[0].g == 8 &&
          e.maVertices[0].b == 7 && e.maVertices[0].a == 6);
    CHECK_F(e.maVertices[0].s, 0.1f);
    CHECK_F(e.maVertices[0].t, 0.2f);
    CHECK_F(e.maVertices[1].x, 3.0f);
    CHECK_F(e.maVertices[1].y, 4.0f);
    CHECK_F(e.maVertices[1].s, 0.3f);
    CHECK_F(e.maVertices[1].t, 0.4f);

    // Draw gates: progress <= 0, then missing texture.
    e.SetScreenCoords(CRect(0.0f, 100.0f, 200.0f, 0.0f));
    e.m_Sprite.mpTexture = (RwTexture*)0x1000;
    ResetDraw();
    e.Draw(); // progress 0
    e.SetProgress(-0.5f);
    e.Draw();
    CHECK(g_primCount == 0 && g_stateCount == 0 &&
          g_setRenderStateCount == 0);
    e.SetProgress(0.5f);
    e.m_Sprite.mpTexture = nullptr;
    e.Draw();
    CHECK(g_primCount == 0 && g_stateCount == 0 &&
          g_setRenderStateCount == 0);

    // Draw: 0.5 -> 8 segments -> 24 verts, type 3, state reset.
    // Rect 200x100, centre (100,50), radius = width * 0.5 = 100
    // for both axes (quirk).
    e.m_Sprite.mpTexture = (RwTexture*)0x1000;
    ResetDraw();
    e.Draw();
    CHECK(g_setRenderStateCount == 1);
    CHECK(g_primCount == 1 && g_primType[0] == 3 &&
          g_primVerts[0] == 24 && g_primPtr[0] == e.maVertices);
    CHECK(g_stateCount == 1 && g_stateId[0] == 1 &&
          g_stateValue[0] == nullptr);
    // Vertex order per segment: centre, outer(i+1), outer(i).
    CHECK_F(e.maVertices[0].x, 100.0f);
    CHECK_F(e.maVertices[0].y, 50.0f);
    CHECK_F(e.maVertices[0].s, 0.5f);
    CHECK_F(e.maVertices[0].t, 0.5f);
    CHECK(e.maVertices[0].r == 9 && e.maVertices[0].a == 6);
    // outer(1): angle pi/8 - pi/2.
    CHECK_F(e.maVertices[1].x, 138.268f);
    CHECK_F(e.maVertices[1].y, -42.388f);
    CHECK_F(e.maVertices[1].s, 0.69134f);
    CHECK_F(e.maVertices[1].t, -0.42388f);
    // outer(0): angle -pi/2, straight down from centre.
    CHECK_F(e.maVertices[2].x, 100.0f);
    CHECK_F(e.maVertices[2].y, -50.0f);
    CHECK_F(e.maVertices[2].s, 0.5f);
    CHECK_F(e.maVertices[2].t, -0.5f);
    CHECK_F(e.maVertices[2].z, 11.0f);

    // Square: radius = width * 0.6 = 120.
    e.m_bSquare = true;
    e.Draw();
    CHECK_F(e.maVertices[2].y, -70.0f);
    e.m_bSquare = false;

    // Segment count: tiny progress still 1, truncates, full 16.
    e.SetProgress(0.01f);
    ResetDraw();
    e.Draw();
    CHECK(g_primVerts[0] == 3);
    e.SetProgress(0.999f);
    ResetDraw();
    e.Draw();
    CHECK(g_primVerts[0] == 45);
    e.SetProgress(1.0f);
    ResetDraw();
    e.Draw();
    CHECK(g_primVerts[0] == 48);
    // NaN progress passes the <= 0 gate, draws 1 segment.
    e.SetProgress(std::numeric_limits<float>::quiet_NaN());
    ResetDraw();
    e.Draw();
    CHECK(g_primCount == 1 && g_primVerts[0] == 3);

    // DrawAll skips explicit-render; ExplicitRender draws it.
    CHoldEffect f(nullptr, false, CRGBA(0, 0, 0, 255), true);
    f.SetScreenCoords(CRect(0.0f, 100.0f, 200.0f, 0.0f));
    f.SetProgress(0.5f);
    f.m_Sprite.mpTexture = (RwTexture*)0x1000;
    e.SetProgress(0.5f);
    ResetDraw();
    CHoldEffect::DrawAll(); // chain: e (drawn), f (skipped)
    CHECK(g_primCount == 1 && g_primPtr[0] == e.maVertices);
    ResetDraw();
    f.ExplicitRender();
    CHECK(g_primCount == 1 && g_primPtr[0] == f.maVertices);
    ResetDraw();
    e.ExplicitRender(); // not explicit: no-op
    CHECK(g_primCount == 0);

    if (failures == 0)
        std::printf("test_hold_effect: all checks passed\n");
    return failures ? 1 : 0;
}
