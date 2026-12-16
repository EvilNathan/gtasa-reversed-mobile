// YesNoScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 2077). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - NoFunc/YesFunc read the callback (and yesData) BEFORE
//   popping, because RemoveTopScreen(false, false) can
//   delete this screen; the callback then runs after the
//   pop. NoFunc null-checks noFunc and calls it with
//   nullptr; YesFunc does NOT null-check yesFunc (a null
//   yesFunc would crash) and passes yesData. The int data
//   argument is unused in both.
// - Render draws the subtitle itself instead of calling
//   ConfirmationScreen::Render (same code, duplicated), and
//   calls the virtual GetMenuLeft() twice (pos.x and the
//   630.0f - left width). The help text/sprite ("FEH_SEL",
//   HID_MAPPING_MENU_ACCEPT = 64) is drawn only when
//   hasBack is FALSE, CHID implements the mapping and the
//   input type is 1. Its x is ScreenToMenuX(width -
//   fmax(width * 0.0f, 12.5f)) - 120.0f (the width * 0.0f
//   term is dead but kept), and the sprite is anchored to
//   DrawTextDirect's return.x - 25/-5, not to that x.
// - The destructor is implicit in the original: D0 is just
//   SelectScreen::~SelectScreen + operator delete.
#include "YesNoScreen.h"

#include <cmath>

// ---- external types/functions (minimal, asm-labelled) ----
extern uint8 theTextRaw[] asm("TheText"); // 0xCA0888
extern uint8 rsGlobalRaw[] asm("RsGlobal"); // width +8, height +0xC

namespace {

extern "C" {
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
int32 CHIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
RwTexture** CHIDGetHelpSprite(const char* name, int32 mapping,
                              CVector2D* uvA, CVector2D* uvB)
    asm("_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_");
void MobileMenuRemoveTopScreen(void* self, bool onlyTop, bool keep)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
// MenuScreen::DrawTextDirect/DrawSprite (canonical
// MenuScreen.h signatures) — not declared on the minimal
// MenuScreen in MobileMenu.h, so reached via asm-labelled
// externs (same as CharSelectScreen.cpp).
CVector2D MenuScreenDrawTextDirect(void* screen, GxtChar* text,
                                   int32 align, int32 font,
                                   CRGBA colour, bool shadow,
                                   CVector2D pos, CVector2D size,
                                   bool wrap, int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
void MenuScreenDrawSprite(void* screen, RwTexture* tex,
                          CRGBA colour, CVector2D a, CVector2D b,
                          CVector2D uvA, CVector2D uvB)
    asm("_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2D"
        "S3_S3_S3_");
} // extern "C"

// gMobileMenu's screenStack is protected in MobileMenu.h;
// reach it through this overlay (offsets TERAMATI). Pop() is
// MenuScreen::PopScreen(false) inlined at both call sites.
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;  // 0x20
    uint32 stackNumEntries;  // 0x24
    MenuScreen** stackData;  // 0x28
    MenuScreen* pendingScreen; // 0x30
};

void Pop() {
    RawMobileMenuStack& menu =
        *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]
            ->SetPreviousScreen(
                menu.stackData[menu.stackNumEntries - 1]);
    MobileMenuRemoveTopScreen(&gMobileMenu, false, false);
}

float ScreenWidth() {
    return static_cast<float>(
        *reinterpret_cast<int32*>(rsGlobalRaw + 8));
}
float ScreenHeight() {
    return static_cast<float>(
        *reinterpret_cast<int32*>(rsGlobalRaw + 0xC));
}

} // namespace

// 0x367660 — screen is really a YesNoScreen*, data unused.
void YesNoScreen::NoFunc(SelectScreen* screen, int32) {
    void (*func)(void*) =
        static_cast<YesNoScreen*>(screen)->noFunc;
    Pop();
    if (func)
        func(nullptr);
}

// 0x3676DC — screen is really a YesNoScreen*, data unused.
void YesNoScreen::YesFunc(SelectScreen* screen, int32) {
    YesNoScreen* self = static_cast<YesNoScreen*>(screen);
    void (*func)(void*) = self->yesFunc;
    void* data = self->yesData;
    Pop();
    func(data); // no null check in the original (quirk)
}

// Implicit in the original: D0 at 0x36774C is just
// SelectScreen::~SelectScreen + operator delete (TERAMATI).
YesNoScreen::~YesNoScreen() {}

// 0x367770
void YesNoScreen::Render(int arg) {
    CharSelectScreen::Render(arg);
    MenuScreenDrawTextDirect(
        this, CTextGet(theTextRaw, subtitle), 0 /* TA_Left */, 1,
        CRGBA(240, 240, 240, 255), true,
        CVector2D(GetMenuLeft(), 70.0f),
        CVector2D(630.0f - GetMenuLeft(), 18.0f), true, nullptr);

    if (!hasBack && CHIDImplements(64) &&
        CHIDGetInputType() == 1) {
        float w = ScreenWidth();
        float posX = ((w - std::fmax(w * 0.0f, 12.5f)) * 480.0f +
                      w * -240.0f) /
                         ScreenHeight() +
                     320.0f - 120.0f;
        CVector2D textPos = MenuScreenDrawTextDirect(
            this, CTextGet(theTextRaw, "FEH_SEL"), 2 /* TA_Right */,
            0, CRGBA(255, 255, 255, 255), true,
            CVector2D(posX, 431.0f), CVector2D(120.0f, 27.0f),
            false, nullptr);
        CVector2D uvA(0.0f, 0.0f), uvB(1.0f, 1.0f);
        RwTexture** pSprite =
            CHIDGetHelpSprite(nullptr, 64, &uvA, &uvB);
        if (pSprite)
            MenuScreenDrawSprite(
                this, *pSprite, CRGBA(255, 255, 255, 255),
                CVector2D(textPos.x - 25.0f, 436.0f),
                CVector2D(textPos.x - 5.0f, 456.0f), uvA, uvB);
    }
}
