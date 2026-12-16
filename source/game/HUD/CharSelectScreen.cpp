// CharSelectScreen — FrontEnd/MobileMenu.cpp (class defined
// in the .cpp at line 1945). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The new-character pick loop starts with a dead destroy
//   check (newCharTex is nullptr on entry); it then re-rolls
//   GetCharTex(), destroying each roll that equals curCharTex,
//   until a different texture comes up. If GetTexture ever
//   returned nullptr for both, the loop would not terminate.
// - Update decrements charCountdown by dt * 0.5 (so the 5.0
//   countdown lasts ~10s of dt) and swaps characters when it
//   goes negative — including NaN, which fails the original
//   b.ge test and therefore also triggers the swap.
// - Render's per-panel alpha table is indexed
//   [panelFlip][panel] with rows {A,B,C}, {C,A,B}, {A,C,B}
//   where A/B/C are clamp01 of (countdown-1)*2,
//   (countdown-0.5)*2 and countdown*2; a panel whose colour
//   alpha byte is 0 is not drawn at all.
// - The destructor does not destroy curCharTex/newCharTex
//   (implicit in the original; only SelectScreen's destructor
//   runs).
#include "CharSelectScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// ---- external types/functions (minimal, asm-labelled) ----
namespace {

extern "C" {
RwTexture* TextureDatabaseGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
void RwTextureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
// MenuScreen::DrawSprite(RwTexture*, CVector2D*, CVector2D*,
// CRGBA*, bool) — not declared on the minimal MenuScreen in
// MobileMenu.h, so reached via an asm-labelled extern (same
// as SelectScreen.cpp).
void MenuScreenDrawSprite(void* screen, RwTexture* tex,
                          CVector2D* pos, CVector2D* uv,
                          CRGBA* colours, bool keepAlpha)
    asm("_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_"
        "P5CRGBAb");
} // extern "C"

// GetCharTex, inlined in the original (no symbol, TERAMATI):
// "menu_char%d" with rand() % 8, refCount bumped by hand.
RwTexture* GetCharTex() {
    char name[0x100];
    std::sprintf(name, "menu_char%d", std::rand() % 8);
    RwTexture* tex = TextureDatabaseGetTexture(name);
    tex->refCount++;
    return tex;
}

float Clamp01(float v) { // fminnm + fcsel lt, TERAMATI form
    float m = std::fmin(v, 1.0f);
    return v < 0.0f ? 0.0f : m;
}

} // namespace

// 0x35B124 (C2 only in the locked build)
CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack) {
    curCharTex = GetCharTex();
    newCharTex = nullptr;
    do {
        if (newCharTex) {
            RwTextureDestroy(newCharTex);
            newCharTex = nullptr;
        }
        newCharTex = GetCharTex();
    } while (newCharTex == curCharTex);
    charCountdown = 5.0f;
    panelFlip = std::rand() % 3;
}

// Implicit in the original: D0 at 0x35B9F0 is just
// SelectScreen::~SelectScreen + operator delete (TERAMATI).
CharSelectScreen::~CharSelectScreen() {}

// 0x35B510
void CharSelectScreen::Update(float dt) {
    charCountdown += dt * -0.5f;
    if (!(charCountdown >= 0.0f)) {
        panelFlip = std::rand() % 3;
        charCountdown = 5.0f;
        if (curCharTex) {
            RwTextureDestroy(curCharTex);
            curCharTex = nullptr;
        }
        curCharTex = newCharTex;
        newCharTex = nullptr;
        do {
            if (newCharTex) {
                RwTextureDestroy(newCharTex);
                newCharTex = nullptr;
            }
            newCharTex = GetCharTex();
        } while (newCharTex == curCharTex);
    }
    SelectScreen::Update(dt);
}

// 0x35B634
void CharSelectScreen::Render(int arg) {
    float cd = charCountdown;
    float a = Clamp01((cd - 1.0f) + (cd - 1.0f));
    float b = Clamp01((cd - 0.5f) + (cd - 0.5f));
    float c = Clamp01(cd + cd);
    const float alphas[3][3] = {
        {a, b, c},
        {c, a, b},
        {a, c, b},
    };
    // Panel UV splits (.rodata 0x73B2E4, TERAMATI).
    static const float panels[3][4] = {
        {0.0f, 0.55f, 0.0f, 0.506f},
        {0.55f, 0.706f, 0.506f, 0.653f},
        {0.706f, 1.0f, 0.653f, 1.0f},
    };

    for (int i = 0; i < 3; i++) {
        float alpha = alphas[panelFlip][i];
        float curAlpha = std::fmin(alpha * 4.0f, 1.0f);
        float fade = 1.0f;
        if (!(alpha <= 0.25f)) // b.le in the original
            fade = 1.0f - (alpha / 0.8f - 0.25f);

        CVector2D pos[4] = {
            CVector2D(panels[i][0] * 200.0f + 23.0f, 15.0f),
            CVector2D(panels[i][1] * 200.0f + 23.0f, 15.0f),
            CVector2D(panels[i][2] * 200.0f + 23.0f, 462.0f),
            CVector2D(panels[i][3] * 200.0f + 23.0f, 462.0f),
        };
        CVector2D uv[4] = {
            CVector2D(panels[i][0], 0.0f),
            CVector2D(panels[i][1], 0.0f),
            CVector2D(panels[i][2], 1.0f),
            CVector2D(panels[i][3], 1.0f),
        };

        CRGBA colour(255, 255, 255,
                     static_cast<uint8>(static_cast<int32>(
                         curAlpha * 255.0f)));
        CRGBA colours[4] = {colour, colour, colour, colour};
        if (colours[0].a != 0)
            MenuScreenDrawSprite(this, curCharTex, pos, uv, colours,
                                 false);

        CRGBA newColour(255, 255, 255,
                        static_cast<uint8>(static_cast<int32>(
                            fade * 255.0f)));
        CRGBA newColours[4] = {newColour, newColour, newColour,
                               newColour};
        if (newColours[0].a != 0)
            MenuScreenDrawSprite(this, newCharTex, pos, uv,
                                 newColours, false);
    }
    SelectScreen::Render(arg);
}

// 0x35B8E8
float CharSelectScreen::GetMenuLeft() { return 245.0f; }
