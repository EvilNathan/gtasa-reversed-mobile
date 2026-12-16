// Host tests for CharSelectScreen
// (source/game/HUD/CharSelectScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_char_select_screen.cpp
//       source/game/HUD/CharSelectScreen.cpp
//       -o /tmp/test_char_select_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CRGBA, TextureDatabaseRuntime::GetTexture,
// MenuScreen::DrawSprite) are weak, out-of-line and come
// first; the not-yet-reversed RwTextureDestroy is a strong
// test double. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs; rand/srand are the real libc ones, seeded.
#undef NDEBUG
#include "../source/game/HUD/CharSelectScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static RwTexture charTexPool[8];
static RwTexture selectorTex;
static std::string texNames;
static int cntDestroy;
static RwTexture* lastDestroyed;
static int cntSelectUpdate, cntSelectRender, cntSelectDtor;
static float lastSelectDt;
static int lastSelectRenderArg;

struct SpriteCall {
    RwTexture* tex;
    CVector2D pos[4];
    CVector2D uv[4];
    CRGBA colours[4];
    bool keepAlpha;
} spriteCalls[16];
static int cntSprite;

// ---- weak stubs for already-reversed symbols -------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

extern "C" WEAK RwTexture* StubGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
extern "C" WEAK RwTexture* StubGetTexture(const char* name) {
    texNames += name;
    texNames += ';';
    if (std::strcmp(name, "menu_selector") == 0)
        return &selectorTex;
    int idx = name[std::strlen(name) - 1] - '0';
    return &charTexPool[idx];
}

extern "C" WEAK void StubDrawSprite(void*, RwTexture* tex,
                                    CVector2D* pos, CVector2D* uv,
                                    CRGBA* colours, bool keepAlpha)
    asm("_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_"
        "P5CRGBAb");
extern "C" WEAK void StubDrawSprite(void*, RwTexture* tex,
                                    CVector2D* pos, CVector2D* uv,
                                    CRGBA* colours, bool keepAlpha) {
    SpriteCall& call = spriteCalls[cntSprite++];
    call.tex = tex;
    for (int i = 0; i < 4; i++) {
        call.pos[i] = pos[i];
        call.uv[i] = uv[i];
        call.colours[i] = colours[i];
    }
    call.keepAlpha = keepAlpha;
}

WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(StubGetTexture("menu_selector")), opacity(0.0f),
      hasBack(hasBack_) {
    arrowTex->refCount++;
}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen*) {}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

WEAK SelectScreen::~SelectScreen() {
    cntSelectDtor++;
    std::free(items.dataPtr);
    std::free(selected.dataPtr);
}
WEAK void SelectScreen::Update(float dt) {
    cntSelectUpdate++;
    lastSelectDt = dt;
}
WEAK void SelectScreen::Render(int arg) {
    cntSelectRender++;
    lastSelectRenderArg = arg;
}
WEAK float SelectScreen::GetMenuLeft() { return 20.0f; }
WEAK float SelectScreen::GetMenuRight() { return 620.0f; }
WEAK bool SelectScreen::LoopSelections() { return true; }
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 70.0f; }
WEAK float SelectScreen::GetYSize(int) { return 40.0f; }
WEAK float SelectScreen::GetEndY() { return 430.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(0, 0, 0, 0); }
WEAK bool SelectScreen::IsScrolling() { return false; }

// ---- strong double: not yet reversed ---------------------------------------
extern "C" void StubDestroyTex(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
extern "C" void StubDestroyTex(RwTexture* tex) {
    cntDestroy++;
    lastDestroyed = tex;
}

// ---- probe -----------------------------------------------------------------
struct Probe : CharSelectScreen {
    Probe(const char* title, bool withBack)
        : CharSelectScreen(title, withBack) {}
    using CharSelectScreen::GetMenuLeft;
    RwTexture* Cur() { return curCharTex; }
    RwTexture* New() { return newCharTex; }
    float Countdown() { return charCountdown; }
    int32 Flip() { return panelFlip; }
    const char* Title() { return titleTag; }
    void SetCountdown(float v) { charCountdown = v; }
    void SetFlip(int32 v) { panelFlip = v; }
};

static void ResetTex() {
    for (int i = 0; i < 8; i++)
        charTexPool[i].refCount = 0;
    selectorTex.refCount = 0;
    texNames.clear();
    cntDestroy = 0;
    lastDestroyed = nullptr;
    cntSprite = 0;
}

int main() {
    // Find a seed whose ctor rolls include a re-roll (new ==
    // cur at least once), simulating with the real rand().
    unsigned seed = 1;
    int expCur = 0, expNew = 0, expFlip = 0, expRolls = 0;
    for (;; seed++) {
        std::srand(seed);
        expCur = std::rand() % 8;
        expRolls = 1;
        do {
            expNew = std::rand() % 8;
            expRolls++;
        } while (expNew == expCur);
        expFlip = std::rand() % 3;
        if (expRolls > 2)
            break;
    }

    // Ctor: texture picks, countdown, panelFlip, base state.
    ResetTex();
    std::srand(seed);
    Probe* probe = new Probe("FEH_AUD", true);
    CHECK(probe->Cur() == &charTexPool[expCur]);
    CHECK(probe->New() == &charTexPool[expNew]);
    CHECK(probe->Flip() == expFlip);
    CHECK_F(probe->Countdown(), 5.0f);
    CHECK(std::strcmp(probe->Title(), "FEH_AUD") == 0);
    CHECK(probe->hasBack);
    CHECK_F(probe->opacity, 0.0f);
    CHECK(selectorTex.refCount == 1);
    // Every roll (including destroyed re-rolls) bumped a
    // refCount; re-rolls were destroyed.
    int refSum = 0;
    for (int i = 0; i < 8; i++)
        refSum += charTexPool[i].refCount;
    CHECK(refSum == expRolls);
    CHECK(cntDestroy == expRolls - 2);
    CHECK(lastDestroyed == &charTexPool[expCur]);
    CHECK(texNames.rfind("menu_selector;", 0) == 0);
    CHECK_F(probe->GetMenuLeft(), 245.0f);

    // Update without swap: countdown drops by dt * 0.5 only.
    RwTexture* curBefore = probe->Cur();
    RwTexture* newBefore = probe->New();
    cntDestroy = 0;
    probe->Update(1.0f);
    CHECK_F(probe->Countdown(), 4.5f);
    CHECK(probe->Cur() == curBefore);
    CHECK(probe->New() == newBefore);
    CHECK(cntDestroy == 0);
    CHECK(cntSelectUpdate == 1);
    CHECK_F(lastSelectDt, 1.0f);

    // Update with swap: old cur destroyed, cur = old new,
    // fresh new != cur, countdown reset, flip re-rolled first.
    std::srand(999);
    int expFlip2 = std::rand() % 3;
    int expNew2;
    do {
        expNew2 = std::rand() % 8;
    } while (&charTexPool[expNew2] == newBefore);
    probe->SetCountdown(0.1f);
    std::srand(999);
    probe->Update(1.0f);
    CHECK(cntDestroy == 1);
    CHECK(lastDestroyed == curBefore);
    CHECK(probe->Cur() == newBefore);
    CHECK(probe->New() == &charTexPool[expNew2]);
    CHECK(probe->New() != probe->Cur());
    CHECK(probe->Flip() == expFlip2);
    CHECK_F(probe->Countdown(), 5.0f);
    CHECK(cntSelectUpdate == 2);

    // NaN countdown also swaps (original b.ge fails on NaN).
    curBefore = probe->Cur();
    newBefore = probe->New();
    cntDestroy = 0;
    probe->SetCountdown(std::nanf(""));
    probe->Update(0.0f);
    CHECK(cntDestroy == 1);
    CHECK(lastDestroyed == curBefore);
    CHECK(probe->Cur() == newBefore);
    CHECK_F(probe->Countdown(), 5.0f);

    // Render, countdown 5: all alphas 1, cur opaque, new
    // faded out completely (alpha byte 0 -> not drawn).
    probe->SetFlip(0);
    cntSprite = 0;
    cntSelectRender = 0;
    probe->Render(7);
    CHECK(cntSprite == 3);
    for (int i = 0; i < 3; i++) {
        CHECK(spriteCalls[i].tex == probe->Cur());
        CHECK(spriteCalls[i].colours[0].a == 255);
        CHECK(spriteCalls[i].colours[0].r == 255);
        CHECK(!spriteCalls[i].keepAlpha);
    }
    CHECK_F(spriteCalls[0].pos[0].x, 23.0f);
    CHECK_F(spriteCalls[0].pos[0].y, 15.0f);
    CHECK_F(spriteCalls[0].pos[1].x, 0.55f * 200.0f + 23.0f);
    CHECK_F(spriteCalls[0].pos[2].y, 462.0f);
    CHECK_F(spriteCalls[0].pos[3].x, 0.506f * 200.0f + 23.0f);
    CHECK_F(spriteCalls[0].uv[1].x, 0.55f);
    CHECK_F(spriteCalls[0].uv[2].y, 1.0f);
    CHECK_F(spriteCalls[2].uv[1].x, 1.0f);
    CHECK(cntSelectRender == 1);
    CHECK(lastSelectRenderArg == 7);

    // Render, countdown 0.4, flip 0: alphas {0, 0, 0.8}.
    probe->SetCountdown(0.4f);
    cntSprite = 0;
    probe->Render(0);
    CHECK(cntSprite == 4);
    CHECK(spriteCalls[0].tex == probe->New());
    CHECK(spriteCalls[0].colours[0].a == 255);
    CHECK(spriteCalls[1].tex == probe->New());
    CHECK(spriteCalls[1].colours[0].a == 255);
    CHECK(spriteCalls[2].tex == probe->Cur());
    CHECK(spriteCalls[2].colours[0].a == 255);
    CHECK(spriteCalls[3].tex == probe->New());
    CHECK(spriteCalls[3].colours[0].a == 63); // 0.25 * 255 trunc

    // Alpha rows for flip 1 / 2 at countdown 0.9:
    // A=0, B=0.8, C=1; rows {C,A,B} and {A,C,B}.
    probe->SetCountdown(0.9f);
    probe->SetFlip(1);
    cntSprite = 0;
    probe->Render(0);
    CHECK(cntSprite == 4);
    CHECK(spriteCalls[0].tex == probe->Cur()); // C=1
    CHECK(spriteCalls[1].tex == probe->New()); // A=0
    CHECK(spriteCalls[2].tex == probe->Cur()); // B=0.8
    CHECK(spriteCalls[3].tex == probe->New());
    CHECK(spriteCalls[3].colours[0].a == 63);
    probe->SetFlip(2);
    cntSprite = 0;
    probe->Render(0);
    CHECK(cntSprite == 4);
    CHECK(spriteCalls[0].tex == probe->New()); // A=0
    CHECK(spriteCalls[1].tex == probe->Cur()); // C=1
    CHECK(spriteCalls[2].tex == probe->Cur()); // B=0.8
    CHECK(spriteCalls[3].tex == probe->New());

    // Destructor: SelectScreen dtor runs, character textures
    // are NOT destroyed (quirk).
    cntDestroy = 0;
    cntSelectDtor = 0;
    delete probe;
    CHECK(cntSelectDtor == 1);
    CHECK(cntDestroy == 0);

    if (failures == 0)
        std::printf("all CharSelectScreen tests passed\n");
    return failures ? 1 : 0;
}
