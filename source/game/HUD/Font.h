#pragma once

#include "../../core/Types.h"

// CFont — Renderer/font.cpp in the original (DWARF font.h:228,
// byte_size 1, all-static; Initialise lives in Core/Init_overlay.cpp
// at 0x55BFEC). All 46 ledger CFont symbols reimplemented in Font.cpp
// from the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device A/B test).
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types/sizes/offsets are DWARF
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. bool8/Bool8
// in DWARF is uint8 here (same ABI/mangling); plain bool stays bool.
// GxtChar is uint16 in DWARF (mangles as 't').
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA / CRect / CSprite2d below are minimal copies (layout
//   TERAMATI from DWARF + use), same pattern as HUD/Radar.h and
//   HUD/MenuManager.h. Including any of those headers next to this
//   one is a redefinition until the coordinator dedupes them into
//   Renderer/Maths headers. CRGBA declares a user ctor+dtor because
//   the original does (DWARF color.h): that makes it non-trivial
//   for calls, so by-value CRGBA arguments pass by invisible
//   reference exactly like the original (TERAMATI at the
//   SetColor/SetDropColor/SetBackgroundColor entry points, which
//   read the colour through a pointer in x0).
// - DWARF also declares GetMaximumWidth, GetRenderedCharacterWidth,
//   GetCharacterSizeFromScript, GetTokenColour, GetDetails and the
//   statics PS2_Button_Cross/PS2_Button_Circle (font.h:247-248),
//   but none of them has a symbol in the locked build/ledger, so
//   they are not declared here (BELUM TERBUKTI where that storage
//   lives; PS2Sprite[0] is never touched by any CFont function).

using GxtChar = uint16;

// CRGBA (Renderer/color.h:13, size 4, r/g/b/a).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA();                                       // external (inlined)
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external 0x6C5998
    ~CRGBA();                                      // external (inlined)
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CRect (Maths/Rect.h:12, size 0x10).
class CRect {
public:
    float left;   // 0x00
    float top;    // 0x04
    float right;  // 0x08
    float bottom; // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CSprite2d minimal (size 8, one texture pointer at 0x00 TERAMATI).
// Only the methods CFont calls are declared.
class CSprite2d {
public:
    void* m_pTexture; // 0x00 (RwTexture*)

    void Delete();                              // 0x6ECCB8
    void SetTexture(char* name);                // 0x6ECCE8
    void SetTexture(char* name, char* mask);    // 0x6ECE54
    void SetRenderState();                      // 0x6ED6C0
    static void DrawRect(CRect const& rect,
                         CRGBA const& colour);  // 0x6EE91C
    static void RenderVertexBuffer();           // 0x6ED3BC
    static void AddToBuffer(CRect const& rect, CRGBA const& colour,
                            float u1, float v1, float u2, float v2,
                            float u3, float v3, float u4,
                            float v4);          // 0x6ECF5C
};
VALIDATE_SIZE(CSprite2d, 0x8);
VALIDATE_OFFSET(CSprite2d, m_pTexture, 0x0);

// CFontSize (DWARF font.h, size 0xD2 TERAMATI). x[0xD0] is the
// replacement-space width written by LoadFontValues
// ([REPLACEMENT_SPACE_CHAR]); x[0x00..0xCF] come from [PROP].
struct CFontSize {
    uint8 x[209];                // 0x00
    uint8 NonProportionalWidth;  // 0xD1
};
VALIDATE_SIZE(CFontSize, 0xD2);
VALIDATE_OFFSET(CFontSize, x, 0x0);
VALIDATE_OFFSET(CFontSize, NonProportionalWidth, 0xD1);

// CFontDetails (DWARF font.h, size 0x40 TERAMATI). Note the packed
// tail: DropColor at 0x37 and EdgeAmount at 0x3B are unaligned in
// the original; the byte layout below reproduces that exactly.
// 0x1F and 0x3D..0x3F are padding (never accessed by CFont).
struct CFontDetails {
    CRGBA Color;            // 0x00
    float ScaleX;           // 0x04
    float ScaleY;           // 0x08
    float Slope;            // 0x0C
    float SlopeRefX;        // 0x10
    float SlopeRefY;        // 0x14
    uint8 Justify;          // 0x18 (bool8)
    uint8 Centre;           // 0x19 (bool8)
    uint8 RightJustify;     // 0x1A (bool8)
    uint8 Background;       // 0x1B (bool8)
    uint8 BackgroundOutline;// 0x1C (bool8)
    uint8 Proportional;     // 0x1D (bool8)
    uint8 Shadow;           // 0x1E (bool8)
    uint8 _pad1F;           // 0x1F
    float AlphaFade;        // 0x20
    CRGBA BGColor;          // 0x24
    float WrapEnd;          // 0x28
    float Centrex;          // 0x2C
    float RightJustifyWrap; // 0x30
    uint8 Style;            // 0x34
    uint8 ExtraFont;        // 0x35
    int8 DropAmount;        // 0x36
    CRGBA DropColor;        // 0x37 (unaligned)
    int8 EdgeAmount;        // 0x3B
    int8 EdgeSpace;         // 0x3C
    uint8 _pad3D[3];        // 0x3D
};
VALIDATE_SIZE(CFontDetails, 0x40);
VALIDATE_OFFSET(CFontDetails, Color, 0x0);
VALIDATE_OFFSET(CFontDetails, ScaleX, 0x4);
VALIDATE_OFFSET(CFontDetails, ScaleY, 0x8);
VALIDATE_OFFSET(CFontDetails, Slope, 0xC);
VALIDATE_OFFSET(CFontDetails, Justify, 0x18);
VALIDATE_OFFSET(CFontDetails, AlphaFade, 0x20);
VALIDATE_OFFSET(CFontDetails, BGColor, 0x24);
VALIDATE_OFFSET(CFontDetails, WrapEnd, 0x28);
VALIDATE_OFFSET(CFontDetails, Style, 0x34);
VALIDATE_OFFSET(CFontDetails, ExtraFont, 0x35);
VALIDATE_OFFSET(CFontDetails, DropAmount, 0x36);
VALIDATE_OFFSET(CFontDetails, DropColor, 0x37);
VALIDATE_OFFSET(CFontDetails, EdgeAmount, 0x3B);
VALIDATE_OFFSET(CFontDetails, EdgeSpace, 0x3C);

// CFontRenderState (DWARF font.h, size 0x30 TERAMATI). This is also
// the header written into fontBuffer by RenderString and read back
// by RenderFontBuffer; the id field is never written by RenderString
// (quirk, TERAMATI) and 0x2F is padding.
struct CFontRenderState {
    int32 id;           // 0x00
    float x;            // 0x04
    float y;            // 0x08
    float ScaleX;       // 0x0C
    float ScaleY;       // 0x10
    CRGBA Colour;       // 0x14
    float PixelsToAdd;  // 0x18
    float Slope;        // 0x1C
    float SlopeRefX;    // 0x20
    float SlopeRefY;    // 0x24
    uint8 Shadow;       // 0x28 (bool8)
    uint8 ExtraFont;    // 0x29
    uint8 Proportional; // 0x2A (bool8)
    uint8 _pad2B;       // 0x2B
    int16 Style;        // 0x2C
    int8 EdgeAmount;    // 0x2E
    uint8 _pad2F;       // 0x2F
};
VALIDATE_SIZE(CFontRenderState, 0x30);
VALIDATE_OFFSET(CFontRenderState, id, 0x0);
VALIDATE_OFFSET(CFontRenderState, x, 0x4);
VALIDATE_OFFSET(CFontRenderState, ScaleX, 0xC);
VALIDATE_OFFSET(CFontRenderState, Colour, 0x14);
VALIDATE_OFFSET(CFontRenderState, PixelsToAdd, 0x18);
VALIDATE_OFFSET(CFontRenderState, Slope, 0x1C);
VALIDATE_OFFSET(CFontRenderState, Shadow, 0x28);
VALIDATE_OFFSET(CFontRenderState, Style, 0x2C);
VALIDATE_OFFSET(CFontRenderState, EdgeAmount, 0x2E);

class CFont {
public:
    static CFontSize Size[2];        // 0xCCC428
    static CSprite2d Sprite[3];      // 0xCCC398
    static CSprite2d PS2Sprite[15];  // 0xCCC3B0
    static CFontDetails Details;     // 0xCCC324
    static uint8 NewLine;            // 0xCCC320 (bool8)
    static uint8 PS2Symbol;          // 0xCCC321
    static CFontRenderState RenderState; // 0xCCC364
    static uint8 UsingJapaneseLanguage;  // 0xCE1770 (Bool8)
    static uint8 UsingRussianLanguage;   // 0xCE1771 (Bool8)
    static uint8 UsingKoreanLanguage;    // 0xCE1772 (Bool8)
    static uint8 UsingEFIGSLanguage;     // 0xCE1773 (Bool8)

    static void LoadFontValues();        // 0x6CC540
    static void Initialise();            // 0x55BFEC
    static void Shutdown();              // 0x6CC824
    static void InitPerFrame();          // 0x6CC898
    static void ClearSpecialLanguages(); // 0x6CBC70
    static void AddEFIGSFont();          // 0x6CBDEC
    static void AddJapaneseTexture();    // 0x6CBCA4
    static void AddRussianTexture();     // 0x6CBE5C
    static void AddStandardTexture();    // 0x6CBD40
    static void PrintChar(float x, float y, GxtChar ch); // 0x6CC8FC
    static void RenderFontBuffer();      // 0x6CCEA0
    static void PrintStringFromBottom(float x, float y,
                                      GxtChar* str);     // 0x6CDE14
    static void PrintString(float x, float y, GxtChar* str); // 0x6CDEB0
    static void RenderString(float x, float y, GxtChar* start,
                             GxtChar* end,
                             float justifySpace);        // 0x6CD7F4
    static int16 GetNumberLines(float x, float y,
                                GxtChar* str);           // 0x6CDEA0
    static void ProcessStringToDisplay(float x, float y,
                                       GxtChar* str);    // 0x6CE14C
    static int16 ProcessCurrentString(uint8 display, float x, float y,
                                      GxtChar* str);     // 0x6CE15C
    static void GetTextRect(CRect* rect, float x, float y,
                            GxtChar* str);               // 0x6CE060
    static float GetCharacterSize(GxtChar ch, bool useRenderState);
    // 0x6CC080; second arg name INFERENSI (selects RenderState
    // ScaleX/EdgeAmount instead of Details in the Japanese path;
    // ignored in the standard path, quirk TERAMATI)
    static float GetStringWidth(GxtChar* str, uint8 wholeString,
                                uint8 introText);        // 0x6CE760
    // arg names INFERENSI: wholeString != 0 measures past the first
    // space; introText != 0 measures with the current intro-text
    // line's scale/style instead of Details (TERAMATI behaviour)
    static float GetStringWidth(GxtChar* str, uint8 wholeString,
                                uint8, uint8);           // 0x6CEE60
    // last two args ignored (quirk TERAMATI)
    static float GetHeight(bool useRenderState);         // 0x6CCE5C
    static float ComputeHeight(float scaleY);            // 0x6CD4A8
    static GxtChar* GetNextSpace(GxtChar* str);          // 0x6CEC80
    static GxtChar* ParseToken(GxtChar* str, CRGBA& colour,
                               uint8 noColour, char* tokenChar);
    // 0x6CD4C8; arg names INFERENSI
    static void FilterOutTokensFromString(GxtChar* str); // 0x6CEF10
    static void SetProportional(uint8 on);               // 0x6CF17C
    static void SetBackground(uint8 on, uint8 outline);  // 0x6CF18C
    static void SetScale(float scale);                   // 0x6CEFBC
    static void SetSlant(float slant);                   // 0x6CEFE8
    static void SetSlantRefPoint(float x, float y);      // 0x6CEFD8
    static void SetColor(CRGBA colour);                  // 0x6CEE0C
    static void SetRightJustifyWrap(float wrap);         // 0x6CF0D0
    static void SetWrapx(float wrap);                    // 0x6CF0B0
    static void SetCentreSize(float size);               // 0x6CF0C0
    static void SetFontStyle(uint8 style);               // 0x6CEFF8
    static void SetAlphaFade(float fade);                // 0x6CF0E0
    static void SetDropShadowPosition(int8 amount);      // 0x6CC8E8
    static void SetDropColor(CRGBA colour);              // 0x6CF0F0
    static void SetEdge(int8 amount);                    // 0x6CF148
    static void SetBackgroundColor(CRGBA colour);        // 0x6CF1A0
    static void SetJustify(uint8 on);                    // 0x6CF1CC
    static void SetOrientation(uint8 orientation);       // 0x6CF1DC
    static GxtChar FindSubFontCharacter(GxtChar ch,
                                        uint8 extraFont); // 0x6CC37C
    static GxtChar RemapCharacterWithoutGraphic(GxtChar ch); // 0x6CC520
    static GxtChar character_code(uint8 ch);             // 0x6CEF94
};
VALIDATE_SIZE(CFont, 0x1);
