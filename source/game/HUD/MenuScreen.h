#pragma once

#include "../../core/Types.h"
#include "../Renderer/Sprite2d.h" // CRGBA, CVector2D, RwTexture

// MenuScreen — original FrontEnd/MobileMenu.h:54 (DWARF, size
// 0x18) + FrontEnd/MobileMenu.cpp. All 27 ledger symbols (26
// unique addresses; D1/D2 alias, no C1 in the locked build)
// reimplemented in MenuScreen.cpp from the arm64 disassembly
// at 0x35387C..0x357E34 (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - This is the canonical MenuScreen + TextAlign definition.
//   MobileMenu.h still carries the minimal MenuScreen from the
//   MobileMenu batch (all-public, no Draw* methods); replace
//   it with an include of this header. SelectScreen.cpp's
//   asm-labelled DrawTextDirect/DrawSlider externs and its
//   void return for DrawTextDirect can then be dropped
//   (DrawText/DrawTextDirect return CVector2D, DWARF).
// - MobileMenu is a friend here (INFERENSI: it reads/writes
//   opacity/hasBack and deletes through MenuScreen* in the
//   original; no friend DIE was found in the class DWARF).
// - Render is pure virtual (vtable slot = __cxa_pure_virtual)
//   but defined out-of-line; the deleting destructor D0 in
//   the locked build is a single `brk #1` trap, so deleting a
//   MenuScreen through the base vtable traps there. Our TU
//   emits a normal D0 instead (C2-only ctor matches).

// TextAlign (MobileMenu.h:48, DWARF enumerators).
enum TextAlign : int32 {
    TA_Left = 0,
    TA_Center = 1,
    TA_Right = 2,
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class MenuScreen {
    friend class MobileMenu;

public:
    RwTexture* arrowTex; // 0x08

protected:
    float opacity; // 0x10
    bool hasBack;  // 0x14

    MenuScreen(bool hasBack_);      // 0x35387C (C2 only)
    virtual ~MenuScreen();          // 0x3538D0
    float GetOpacity() const { return opacity; } // inline, no symbol
    virtual void Update(float dt);  // 0x353910
    virtual void Render(int) = 0;   // pure; body 0x3544CC
    virtual void GainedFocus();     // 0x357E0C (no-op)
    static void PushScreen(MenuScreen* screen, bool immediate);
    // 0x3544E8
    static void PopScreen(bool onlyTop); // 0x3546DC

public:
    virtual void SetPreviousScreen(MenuScreen* prev); // 0x357E10 (no-op)
    virtual bool IsFlowScreen();            // 0x357E14 (false)
    virtual bool IsPauseScreen();           // 0x357E1C (false)
    virtual bool IsSaveLoadDeleteScreen();  // 0x357E24 (false)

    // The Draw* helpers scale colour alpha by opacity IN PLACE
    // (by-value CRGBA arrives by invisible reference), so the
    // caller's colour arrays / position arrays are mutated
    // (TERAMATI).
    void DrawQuad(CVector2D a, CVector2D b, CRGBA* colours);
    // 0x354858
    void DrawQuad(CVector2D a, CVector2D b, CRGBA colour);
    // 0x354A30
    void DrawQuad(CVector2D* pos, CRGBA* colours); // 0x354B74
    void DrawSprite(RwTexture* tex, CVector2D* pos, CVector2D* uv,
                    CRGBA* colours, bool keepAlpha); // 0x354390
    void DrawSprite(RwTexture* tex, CRGBA colour, CVector2D a,
                    CVector2D b, CVector2D uvA, CVector2D uvB);
    // 0x35422C
    void DrawSprite(RwTexture* tex, CRGBA colour, CVector2D a,
                    CVector2D b, bool keepAlpha); // 0x354FF4
    bool DoesTextWrap(uint16* text, int font, CVector2D size);
    // 0x35525C
    CVector2D DrawTextDirect(uint16* text, TextAlign align, int font,
                             CRGBA colour, bool shadow, CVector2D pos,
                             CVector2D size, bool wrap, int* numLines);
    // 0x3552F8; returns (left, right) in menu coordinates
    CVector2D DrawText(const char* tag, TextAlign align, int font,
                       CRGBA colour, bool shadow, CVector2D pos,
                       CVector2D size, bool wrap); // 0x35417C
    CVector2D DrawText(uint16* text, TextAlign align, int font,
                       CRGBA colour, bool shadow, CVector2D pos,
                       CVector2D size, bool wrap); // 0x3555A8
    // Second bool is unused in the locked build (TERAMATI);
    // the first gates the slider nub.
    void DrawSlider(CVector2D pos, CVector2D end, float frac,
                    bool drawNub, uint8 alpha, bool unused);
    // 0x3555DC
    virtual void OnBack();          // 0x355AFC
    virtual void DrawBack(bool drawSelectHelp); // 0x3539BC
    virtual bool IsFlow();          // 0x357E2C (false)
};
VALIDATE_SIZE(MenuScreen, 0x18);
VALIDATE_OFFSET(MenuScreen, arrowTex, 0x8);
// Protected members: validate through a derived shell.
struct MenuScreenLayoutCheck : MenuScreen {
    static void Check() {
        VALIDATE_OFFSET(MenuScreenLayoutCheck, opacity, 0x10);
        VALIDATE_OFFSET(MenuScreenLayoutCheck, hasBack, 0x14);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
