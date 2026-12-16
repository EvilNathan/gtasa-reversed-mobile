// Host tests for CTapEffect (reversed, not device-verified).
// Stubs for symbols already reversed in the repo are weak and
// come first (out-of-line); stubs for not-yet-reversed externals
// are strong so the recording stub wins over inert weak stubs
// elsewhere. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/TapEffect.h"

#include <cmath>
#include <cstdio>
#include <cstring>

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
static int g_texCalls;
static char g_texName[64];
static int g_dummyTexture;
static void* g_drawSprite[16];
static CRect g_drawRect[16];
static uint32 g_drawColour[16]; // r | g<<8 | b<<16 | a<<24
static int g_drawCalls;

// ---- weak stubs: already reversed ---------------------------------
// CSprite2d ctor/dtor: Renderer/Sprite2d.cpp.
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
// CWidget::SetTextureStatic + m_fElapsedTime: HUD/Widget.cpp.
WEAK void CWidget::SetTextureStatic(CSprite2d& sprite, char* name) {
    g_texCalls++;
    std::strncpy(g_texName, name, sizeof(g_texName) - 1);
    sprite.m_pTexture = &g_dummyTexture;
}
WEAK double CWidget::m_fElapsedTime;

// ---- strong stubs: not yet reversed -------------------------------
// CRGBA(uint8,uint8,uint8,uint8) 0x6C5998, still unmapped.
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
// CSprite2d::Draw(CRect const&, CRGBA const&) 0x6ED6E0.
void SpriteDrawStub(void* sprite, CRect const& rect,
                    CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
void SpriteDrawStub(void* sprite, CRect const& rect,
                    CRGBA const& colour) {
    if (g_drawCalls < 16) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = (uint32)colour.r |
                                    (uint32)colour.g << 8 |
                                    (uint32)colour.b << 16 |
                                    (uint32)colour.a << 24;
    }
    g_drawCalls++;
}
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStubType RsGlobalStub asm("RsGlobal");

static void Reset() {
    g_texCalls = 0;
    g_texName[0] = '\0';
    g_drawCalls = 0;
    CWidget::m_fElapsedTime = 0.0;
    RsGlobalStub.maximumWidth = 1280;
    RsGlobalStub.maximumHeight = 896;
}

// Delete every remaining effect through the chain head (the
// destructor unlinks, so this terminates with head/tail null).
static void Drain() {
    while (CTapEffect::m_pChainHead)
        delete CTapEffect::m_pChainHead;
    CHECK(CTapEffect::m_pChainTail == nullptr);
}

int main() {
    // ---- empty chain: UpdateAll/DrawAll are no-ops ----
    Reset();
    CHECK(CTapEffect::m_pChainHead == nullptr);
    CHECK(CTapEffect::m_pChainTail == nullptr);
    CTapEffect::UpdateAll();
    CTapEffect::DrawAll();
    CHECK(g_drawCalls == 0);

    // ---- ctor: chain append, reference-space conversion ----
    Reset();
    CTapEffect* a = new CTapEffect("hud_circle", CVector2D(320, 224));
    CHECK(CTapEffect::m_pChainHead == a);
    CHECK(CTapEffect::m_pChainTail == a);
    CHECK(a->m_pPrev == nullptr && a->m_pNext == nullptr);
    CHECK_F(a->m_vecScreen.x, 160.0f); // 320/1280*640
    CHECK_F(a->m_vecScreen.y, 112.0f); // 224/896*448
    CHECK_F(a->m_fScale, 0.0f);
    CHECK_F(a->m_fRate, 200.0f);
    CHECK_F(a->m_RectScreen.left, 1000000.0f);
    CHECK_F(a->m_RectScreen.top, -1000000.0f);
    CHECK_F(a->m_RectScreen.right, -1000000.0f);
    CHECK_F(a->m_RectScreen.bottom, 1000000.0f);
    CHECK(g_texCalls == 1);
    CHECK(std::strcmp(g_texName, "hud_circle") == 0);
    CHECK(a->m_Sprite.m_pTexture == &g_dummyTexture);

    CTapEffect* b = new CTapEffect(nullptr, CVector2D(1280, 896));
    CHECK(g_texCalls == 1); // null name: no texture load
    CHECK(b->m_Sprite.m_pTexture == nullptr);
    CHECK_F(b->m_vecScreen.x, 640.0f);
    CHECK_F(b->m_vecScreen.y, 448.0f);
    CTapEffect* c = new CTapEffect("hud_circle", CVector2D(0, 0));
    CHECK(CTapEffect::m_pChainHead == a);
    CHECK(CTapEffect::m_pChainTail == c);
    CHECK(a->m_pNext == b && b->m_pPrev == a);
    CHECK(b->m_pNext == c && c->m_pPrev == b);
    CHECK(c->m_pNext == nullptr);

    // ---- dtor: unlink middle, then head, then tail ----
    delete b;
    CHECK(a->m_pNext == c && c->m_pPrev == a);
    CHECK(CTapEffect::m_pChainHead == a);
    CHECK(CTapEffect::m_pChainTail == c);
    delete a;
    CHECK(CTapEffect::m_pChainHead == c);
    CHECK(c->m_pPrev == nullptr);
    delete c;
    CHECK(CTapEffect::m_pChainHead == nullptr);
    CHECK(CTapEffect::m_pChainTail == nullptr);

    // ---- Update: scale/rate integration + rect ----
    Reset();
    a = new CTapEffect("hud_circle", CVector2D(320, 224));
    CWidget::m_fElapsedTime = 0.1;
    a->Update(); // scale 0+0.1*200, rate 200-25
    CHECK_F(a->m_fScale, 20.0f);
    CHECK_F(a->m_fRate, 175.0f);
    // centre (160*2, 112*2), half-extent 2*20 (X factor both axes)
    CHECK_F(a->m_RectScreen.left, 280.0f);
    CHECK_F(a->m_RectScreen.top, 264.0f);
    CHECK_F(a->m_RectScreen.right, 360.0f);
    CHECK_F(a->m_RectScreen.bottom, 184.0f);

    // Non-640x448 aspect: extent still uses the X factor (quirk).
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 448 * 4;
    CWidget::m_fElapsedTime = 0.0;
    a->Update(); // scale/rate unchanged, rect recomputed
    CHECK_F(a->m_fScale, 20.0f);
    // centre (160*1, 112*4), half-extent 1*20 on both axes
    CHECK_F(a->m_RectScreen.left, 140.0f);
    CHECK_F(a->m_RectScreen.top, 468.0f);
    CHECK_F(a->m_RectScreen.right, 180.0f);
    CHECK_F(a->m_RectScreen.bottom, 428.0f);

    // ---- Update: rate floor at 25 ----
    a->m_fRate = 30.0f;
    CWidget::m_fElapsedTime = 1.0;
    a->Update(); // rate 30-250 -> floored; scale 20+30 (old rate)
    CHECK_F(a->m_fRate, 25.0f);
    CHECK_F(a->m_fScale, 50.0f);
    Drain();

    // ---- Update: scale past 60 deletes itself ----
    Reset();
    a = new CTapEffect("hud_circle", CVector2D(0, 0));
    b = new CTapEffect("hud_circle", CVector2D(0, 0));
    a->m_fScale = 59.0f;
    a->m_fRate = 200.0f;
    CWidget::m_fElapsedTime = 0.1; // a: 59+20=79 > 60, self-delete
    CTapEffect::UpdateAll();       // b must still be visited
    CHECK(CTapEffect::m_pChainHead == b);
    CHECK(CTapEffect::m_pChainTail == b);
    CHECK(b->m_pPrev == nullptr && b->m_pNext == nullptr);
    CHECK_F(b->m_fScale, 20.0f);
    // Exactly 60 survives (strict >).
    b->m_fScale = 40.0f;
    b->m_fRate = 200.0f;
    CTapEffect::UpdateAll(); // 40+20=60, kept
    CHECK(CTapEffect::m_pChainHead == b);
    CHECK_F(b->m_fScale, 60.0f);
    Drain();

    // ---- Draw: texture gate + alpha curve ----
    Reset();
    a = new CTapEffect(nullptr, CVector2D(320, 224));
    a->m_RectScreen = CRect(1, 4, 3, 2);
    a->Draw(); // no texture
    CHECK(g_drawCalls == 0);
    a->m_Sprite.m_pTexture = &g_dummyTexture;
    a->m_fScale = 30.0f; // boundary: still full alpha
    a->Draw();
    CHECK(g_drawCalls == 1);
    CHECK(g_drawSprite[0] == &a->m_Sprite);
    CHECK_F(g_drawRect[0].left, 1.0f);
    CHECK_F(g_drawRect[0].top, 4.0f);
    CHECK(g_drawColour[0] == (255u | 255u << 8 | 255u << 16 |
                              128u << 24));
    a->m_fScale = 45.0f; // 128 + (15/-30)*128 = 64
    a->Draw();
    CHECK((g_drawColour[1] >> 24) == 64u);
    a->m_fScale = 60.0f; // alpha 0, still drawn (no alpha gate)
    a->Draw();
    CHECK(g_drawCalls == 3);
    CHECK((g_drawColour[2] >> 24) == 0u);
    a->m_fScale = 90.0f; // alpha -128 wraps to 128 in uint8 (quirk)
    a->Draw();
    CHECK((g_drawColour[3] >> 24) == 128u);
    Drain();

    // ---- DrawAll: chain order, textureless skipped ----
    Reset();
    a = new CTapEffect("hud_circle", CVector2D(0, 0));
    b = new CTapEffect(nullptr, CVector2D(0, 0));
    c = new CTapEffect("hud_circle", CVector2D(0, 0));
    a->m_RectScreen = CRect(10, 0, 0, 0);
    c->m_RectScreen = CRect(30, 0, 0, 0);
    CTapEffect::DrawAll();
    CHECK(g_drawCalls == 2);
    CHECK(g_drawSprite[0] == &a->m_Sprite);
    CHECK(g_drawSprite[1] == &c->m_Sprite);
    CHECK_F(g_drawRect[0].left, 10.0f);
    CHECK_F(g_drawRect[1].left, 30.0f);
    Drain();

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
