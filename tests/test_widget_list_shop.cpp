// Host tests for CWidgetListShop (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; stubs for not-yet-reversed symbols that have a
// weak inert stub in collision_stubs.cpp (FindPlayerPed,
// GxtCharStrcpy/GxtCharStrcat, AsciiToGxtChar, RsGlobal) are
// strong. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetListShop.h"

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
static int g_loadDbCount, g_unloadDbCount, g_baseUpdateCount;
static int g_baseDrawCount, g_renderCount, g_drawRectCount;
static int g_drawRect4Count, g_spriteDrawCount, g_setTextureCount;
static int g_spriteDtorCount, g_printCount, g_closeCount;
static bool g_enabled;
static CRGBA g_lastRectColour{0, 0, 0, 0};
static CRGBA g_lastFontColour{0, 0, 0, 0};
static CRect g_lastScissor, g_lastThumbRect;
static float g_fade = 1.0f, g_fontScale, g_shrinkArg;
static float g_stringWidth = 10.0f;
static float g_printX[16], g_printY[16];
static char g_printText[16][64];
static char g_lastTexture[64], g_dirLog[4][32];
static int g_dirCount;
static uint16 g_textBuffer[256];
static void* g_ped;
static char const* g_lines[16];
static int g_lineCount, g_lineIndex;

static void RecordPrint(float x, float y, uint16* text) {
    if (g_printCount < 16) {
        g_printX[g_printCount] = x;
        g_printY[g_printCount] = y;
        int i = 0;
        if (text) {
            while (text[i] && i < 63) {
                g_printText[g_printCount][i] = (char)text[i];
                i++;
            }
        }
        g_printText[g_printCount][i] = '\0';
    }
    g_printCount++;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }
WEAK void CSprite2d::SetTexture(char* name) {
    g_setTextureCount++;
    std::strcpy(g_lastTexture, name);
    m_pTexture = name;
}
WEAK void CSprite2d::DrawRect(CRect const& rect,
                              CRGBA const& colour) {
    g_drawRectCount++;
    g_lastThumbRect = rect;
    g_lastRectColour = colour;
}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos, uint32,
                      HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255), m_bEnabled(true),
      m_bCachedEnabled(true), m_nTouchIndex(0), m_nFrameCount(0),
      m_nFlags(0), m_fUserData(0.0f), m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::SetEnabled(bool enabled) { g_enabled = enabled; }
WEAK void CWidget::SetScissor(CRect& rect) { g_lastScissor = rect; }
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&, bool) {
    return false;
}
WEAK void CWidget::DrawHelpIcon(char const*, float, float, float,
                                int32) {}
WEAK void CWidget::Draw() {}
WEAK float CWidget::GetPinchDistance() { return 0.0f; }
WEAK float CWidget::GetWidgetValue() { return 0.0f; }
WEAK void CWidget::GetWidgetValue2(float*, float*) {}
WEAK bool CWidget::IsButton() { return false; }
WEAK bool CWidget::IsDoubleTapped() { return false; }
WEAK bool CWidget::IsHeldDown() { return false; }
WEAK bool CWidget::IsPinchZooming(CVector2D*) { return false; }
WEAK bool CWidget::IsReleased(CVector2D*) { return false; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return false; }
WEAK void CWidget::OnInitialTouch() {}
WEAK void CWidget::OnPinchZoomStart() {}
WEAK void CWidget::OnReleasedTouch() {}
WEAK void CWidget::OnSwipeTouch() {}
WEAK void CWidget::Pulsate() {}
WEAK void CWidget::SetEquippedItem(int32) {}
WEAK void CWidget::SetSliderRange(float, float) {}
WEAK void CWidget::SetWidgetValue(float) {}
WEAK void CWidget::SetWidgetValue2(float, float) {}
WEAK void CWidget::SetWidgetValue3(float, float, float) {}
WEAK void CWidget::SetWidgetInfo(char*, float, bool, bool, bool,
                                 bool, int32) {}
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                                  char*) {}
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}

WEAK CWidgetList::CWidgetList(char const*, WidgetPosition const& pos,
                              char const** entries, int32 numEntries,
                              bool, bool localize, bool showNumbers)
    : CWidget(nullptr, pos, 0, HID_MAPPING_UNKNOWN),
      m_ColorBorder(255, 255, 255, 255),
      m_ColorSelectedItemLeft(192, 192, 192, 192),
      m_ColorSelectedItemRight(192, 192, 192, 192),
      m_ColorEvenItem(255, 0, 0, 192), m_ColorOddItem(192, 0, 0, 192),
      m_ColorEquippedItem(192, 0, 0, 255) {
    m_nEntries = numEntries < 256 ? numEntries : 256;
    m_bLocalize = localize;
    m_bAlwaysHasSelection = false;
    m_bScrolling = false;
    m_bShowNumbers = showNumbers;
    m_fRowHeight = 15.0f;
    m_fScroll = m_fScrollVelocity = 0.0f;
    m_nSelectedItem = m_nEquippedItem = -1;
    for (int32 i = 0; i < m_nEntries; i++)
        m_ItemData[i] =
            ItemData(entries[i], "0", CRect(0.0f, 1.0f, 1.0f, 0.0f),
                     CRGBA(255, 255, 255, 255), false);
}
WEAK CWidgetList::~CWidgetList() {}
WEAK void CWidgetList::AddItem(char const* name, char const* price) {
    m_ItemData[m_nEntries] =
        ItemData(name, price, CRect(0.0f, 1.0f, 1.0f, 0.0f),
                 CRGBA(255, 255, 255, 255), false);
    m_nEntries++;
}
WEAK void CWidgetList::Draw() { g_baseDrawCount++; }
WEAK float CWidgetList::GetAlphaAtIndex(int32) { return g_fade; }
WEAK float CWidgetList::GetWidgetValue() { return 0.0f; }
WEAK bool CWidgetList::IsReleased(CVector2D*) { return false; }
WEAK bool CWidgetList::IsSwiped() { return false; }
WEAK bool CWidgetList::IsSwipedLeft() { return false; }
WEAK bool CWidgetList::IsSwipedRight() { return false; }
WEAK void CWidgetList::OnInitialTouch() {}
WEAK void CWidgetList::SetEquippedItem(int32) {}
WEAK void CWidgetList::SetWidgetValue(float) {}
WEAK void CWidgetList::ShrinkTextToFit(float maxWidth) {
    g_shrinkArg = maxWidth;
}
WEAK void CWidgetList::Update() { g_baseUpdateCount++; }
WEAK void CWidgetList::Visualize() {}

WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetWrapx(float) {}
WEAK void CFont::SetOrientation(uint8) {}
WEAK void CFont::SetCentreSize(float) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void CFont::SetColor(CRGBA colour) { g_lastFontColour = colour; }
WEAK void CFont::SetDropColor(CRGBA) {}
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    RecordPrint(x, y, text);
}

// ---- weak stubs: external asm-labelled, already reversed ----------
WEAK void RenderFontBufferStub()
    asm("_ZN5CFont16RenderFontBufferEv");
WEAK void RenderFontBufferStub() { g_renderCount++; }
WEAK float FontHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontHeightStub(bool) { return 20.0f; }
WEAK float FontWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontWidthStub(uint16*, uint8, uint8) {
    return g_stringWidth;
}
WEAK char TheTextStub asm("TheText");
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    int i = 0;
    while (key[i]) {
        g_textBuffer[i] = (uint8)key[i];
        i++;
    }
    g_textBuffer[i] = 0;
    return g_textBuffer;
}
WEAK void DrawRect4Stub(CRect const&, CRGBA const&, CRGBA const&,
                        CRGBA const&, CRGBA const&)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const&, CRGBA const&, CRGBA const&,
                        CRGBA const&, CRGBA const&) {
    g_drawRect4Count++;
}
WEAK void SpriteDrawStub(CSprite2d*, CRect const&, CRGBA const&,
                         float, float, float, float, float, float,
                         float, float)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
WEAK void SpriteDrawStub(CSprite2d*, CRect const& rect,
                         CRGBA const& colour, float, float, float,
                         float, float, float, float, float) {
    g_spriteDrawCount++;
    g_lastThumbRect = rect;
    g_lastRectColour = colour;
}
struct RwRGBAStub {
    uint8 r, g, b, a;
};
WEAK RwRGBAStub VehicleColourTableStub[128]
    asm("_ZN17CVehicleModelInfo21ms_vehicleColourTableE");
WEAK void LoadAllStub()
    asm("_ZN15CTouchInterface17LoadAllTextureDBsEv");
WEAK void LoadAllStub() { g_loadDbCount++; }
WEAK void UnloadAllStub()
    asm("_ZN15CTouchInterface19UnloadAllTextureDBsEv");
WEAK void UnloadAllStub() { g_unloadDbCount++; }
WEAK void SetDirStub(char const* dir) asm("_ZN8CFileMgr6SetDirEPKc");
WEAK void SetDirStub(char const* dir) {
    if (g_dirCount < 4)
        std::strcpy(g_dirLog[g_dirCount], dir);
    g_dirCount++;
}
WEAK uint64 OpenFileStub(char const*, char const*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
WEAK uint64 OpenFileStub(char const*, char const*) { return 42; }
WEAK int32 CloseFileStub(uint64) asm("_ZN8CFileMgr9CloseFileEy");
WEAK int32 CloseFileStub(uint64) {
    g_closeCount++;
    return 0;
}
WEAK char* LoadLineStub(uint64) asm("_ZN11CFileLoader8LoadLineEy");
WEAK char* LoadLineStub(uint64) {
    return g_lineIndex < g_lineCount
               ? const_cast<char*>(g_lines[g_lineIndex++])
               : nullptr;
}

// ---- strong stubs: not yet reversed, weak inert in collision ------
void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerPedStub(int32) { return g_ped; }
uint16* GxtCharStrcpyStub(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");
uint16* GxtCharStrcpyStub(uint16* dst, uint16 const* src) {
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
    return dst;
}
uint16* GxtCharStrcatStub(uint16* dst, uint16* src)
    asm("_Z13GxtCharStrcatPtS_");
uint16* GxtCharStrcatStub(uint16* dst, uint16* src) {
    int i = 0, j = 0;
    while (dst[i])
        i++;
    while (src[j])
        dst[i++] = src[j++];
    dst[i] = 0;
    return dst;
}
void AsciiToGxtChar(char const* ascii, uint16* gxt) {
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
}
struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub RsGlobalStubStorage asm("RsGlobal");

int main() {
    RsGlobalStubStorage.maximumWidth = 640;
    RsGlobalStubStorage.maximumHeight = 448;
    VehicleColourTableStub[3] = {10, 20, 30, 40};

    // Static file entries default-constructed empty.
    CHECK(CWidgetListShop::m_FileEntry[0].m_szItemName[0] == '\0');
    CHECK_F(CWidgetListShop::m_FileEntry[0].m_RectUVs.top, 1.0f);
    CHECK(CWidgetListShop::m_FileEntry[799].m_Color.a == 255);

    // LoadFromFile: comments/empty/duplicate skipped, defaults.
    g_lines[0] = "; comment";
    g_lines[1] = "";
    g_lines[2] = "HAT hattex 0.1 0.2 0.3 0.4 1 2 3 4 TRUE";
    g_lines[3] = "hat other 0 0 1 1 9 9 9 9 FALSE"; // duplicate
    g_lines[4] = "SHOE shoetex";
    g_lineCount = 5;
    CWidgetListShop::LoadFromFile();
    CHECK(g_dirCount == 2 && std::strcmp(g_dirLog[0], "data") == 0 &&
          g_dirLog[1][0] == '\0');
    CHECK(g_closeCount == 1);
    CHECK(std::strcmp(CWidgetListShop::m_FileEntry[0].m_szItemName,
                      "HAT") == 0);
    CHECK(std::strcmp(CWidgetListShop::m_FileEntry[0].m_szFileName,
                      "hattex") == 0);
    CHECK_F(CWidgetListShop::m_FileEntry[0].m_RectUVs.left, 0.1f);
    CHECK_F(CWidgetListShop::m_FileEntry[0].m_RectUVs.bottom, 0.4f);
    CHECK(CWidgetListShop::m_FileEntry[0].m_Color.r == 1 &&
          CWidgetListShop::m_FileEntry[0].m_Color.a == 4);
    CHECK(CWidgetListShop::m_FileEntry[0].m_bBorder);
    CHECK(std::strcmp(CWidgetListShop::m_FileEntry[1].m_szItemName,
                      "SHOE") == 0);
    // Partial line: UV defaults (0,0,1,1), white, no border.
    CHECK_F(CWidgetListShop::m_FileEntry[1].m_RectUVs.top, 0.0f);
    CHECK_F(CWidgetListShop::m_FileEntry[1].m_RectUVs.right, 1.0f);
    CHECK(CWidgetListShop::m_FileEntry[1].m_Color.r == 255);
    CHECK(!CWidgetListShop::m_FileEntry[1].m_bBorder);
    CHECK(CWidgetListShop::m_FileEntry[2].m_szItemName[0] == '\0');

    // Ctor: title first, texture second; AssignImage per entry.
    char const* entries[] = {"hat", "CARCOL1"};
    CWidgetListShop* shop = new CWidgetListShop(
        "SHOP_T", "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f),
        entries, 2, true);
    CHECK(std::strcmp(shop->m_szTitle, "SHOP_T") == 0);
    CHECK(std::strcmp(shop->GetName(), "ListShop") == 0);
    CHECK(shop->m_bShowThumbs && shop->m_bLocalize &&
          !shop->m_bShowNumbers && shop->m_bAlwaysHasSelection);
    CHECK(shop->m_nSelectedItem == 0);
    CHECK((shop->m_nFlags & 4) != 0);
    CHECK_F(shop->m_fRowHeight, 40.0f);
    CHECK(shop->m_ColorBorder.a == 0);
    CHECK(shop->m_ColorSelectedItemLeft.a == 64);
    CHECK(shop->m_ColorSelectedItemRight.a == 32);
    CHECK(shop->m_ColorEvenItem.a == 0 && shop->m_ColorOddItem.a == 0);
    CHECK(shop->m_ColorEquippedItem.r == 192); // base value kept
    CHECK(g_loadDbCount == 2 && g_unloadDbCount == 2);
    // "hat" matched HAT (case-insensitive): texture/UV/colour set.
    CHECK(g_setTextureCount == 1);
    CHECK(std::strcmp(g_lastTexture, "hattex") == 0);
    CHECK(shop->m_ItemData[0].m_Sprite.m_pTexture != nullptr);
    CHECK_F(shop->m_ItemData[0].m_RectUVs.left, 0.1f);
    CHECK(shop->m_ItemData[0].m_bBorder);

    // AssignImages re-runs AssignImage for every entry.
    shop->AssignImages();
    CHECK(g_loadDbCount == 4 && g_unloadDbCount == 4);

    // AddItem: REMCLT turns thumbnails off.
    shop->AddItem("plain", "500");
    CHECK(shop->m_nEntries == 3 && shop->m_bShowThumbs);
    shop->AddItem("remclt", "0");
    CHECK(shop->m_nEntries == 4 && !shop->m_bShowThumbs);
    shop->m_bShowThumbs = true;

    // Update: force-enabled, base update, scissor geometry.
    shop->m_RectScreen = CRect(10.0f, 200.0f, 210.0f, 0.0f);
    g_enabled = false;
    shop->Update();
    CHECK(g_enabled && g_baseUpdateCount == 1);
    CHECK_F(shop->m_RectScissor.left, 12.0f);
    CHECK_F(shop->m_RectScissor.top, 238.0f); // 40 + (200-2)
    CHECK_F(shop->m_RectScissor.right, 208.0f);
    CHECK_F(shop->m_RectScissor.bottom, -38.0f); // 0+2-40

    // Draw.
    shop->m_nEntries = 2;
    shop->m_RectScreen = CRect(0.0f, 200.0f, 200.0f, 0.0f);
    shop->m_RectClient = CRect(2.0f, 198.0f, 198.0f, 0.0f);
    std::strcpy(shop->m_ItemData[0].m_szItemPrice, "500");
    std::strcpy(shop->m_ItemData[1].m_szItemPrice, "0");
    shop->m_ItemData[1].m_Sprite.m_pTexture =
        const_cast<char*>("tex");
    shop->m_Color = CRGBA(255, 255, 255, 128);
    g_fade = 0.5f;
    g_stringWidth = 10.0f;
    g_printCount = g_renderCount = g_drawRectCount = 0;
    g_drawRect4Count = g_spriteDrawCount = g_baseDrawCount = 0;
    shop->Draw();
    CHECK(g_drawRect4Count == 1 && g_baseDrawCount == 1);
    // Item 0: border rect + sprite; item 1: CARCOL needs a ped.
    CHECK(g_drawRectCount == 1 && g_spriteDrawCount == 1);
    CHECK(g_lastRectColour.r == 1); // 1/255*255, fade on alpha only
    CHECK(g_lastRectColour.a == 1); // 0.5*(4/255)*128 = 1.003
    // Last ShrinkTextToFit is item 1 (no border inset):
    // client.top - thumb.right - pad*4.
    CHECK_F(g_shrinkArg, 198.0f - 40.0f - 12.0f);
    // Prints: name+price for item 0, name for item 1, title.
    CHECK(g_printCount == 4);
    CHECK(std::strcmp(g_printText[0], "hat") == 0);
    CHECK_F(g_printX[0], 46.0f); // pad 3 + thumb 35 + inset left 8
    CHECK_F(g_printY[0], 20.0f - 20.0f - 2.0f);
    CHECK(std::strcmp(g_printText[1], "DOLLAR500") == 0);
    CHECK_F(g_printY[1], 22.0f);
    CHECK(g_lastFontColour.r == 255); // title colour last
    CHECK(std::strcmp(g_printText[2], "CARCOL1") == 0);
    CHECK(std::strcmp(g_printText[3], "SHOP_T") == 0);
    CHECK_F(g_printX[3], 7.0f);  // client.left 2 + 5
    CHECK_F(g_printY[3], 34.8f); // 448*0.1 - 20*0.5
    CHECK_F(shop->m_fTextScale, 40.0f * 0.08f);
    CHECK_F(g_lastScissor.left, 0.0f); // cleared for the title

    // CARCOL1 with a player vehicle: colour-table fill.
    static unsigned char pedStorage[0x800];
    static unsigned char vehicleStorage[0x600];
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(vehicleStorage, 0, sizeof(vehicleStorage));
    *reinterpret_cast<void**>(pedStorage + 0x708) = vehicleStorage;
    vehicleStorage[0x574] = 3;
    g_ped = pedStorage;
    g_drawRectCount = 0;
    shop->m_nEntries = 2;
    shop->Draw();
    CHECK(g_drawRectCount == 2); // border + CARCOL fill
    CHECK(g_lastRectColour.r == 10 && g_lastRectColour.g == 20 &&
          g_lastRectColour.b == 30);
    g_ped = nullptr;

    // Title shrink: width over the available space scales down.
    g_stringWidth = 1000.0f;
    shop->m_nEntries = 0;
    shop->Draw();
    float const available = (198.0f - 7.0f) + 640.0f / -640.0f * 10.0f;
    CHECK_F(shop->m_fTextScale, available / 1000.0f * 3.2f);

    // Null title becomes "".
    CWidgetListShop* shop2 = new CWidgetListShop(
        nullptr, "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f),
        entries, 0, false);
    CHECK(shop2->m_szTitle[0] == '\0' && !shop2->m_bShowThumbs);
    delete shop2;

    int const dtorsBefore = g_spriteDtorCount;
    delete shop; // deleting destructor (D0)
    CHECK(g_spriteDtorCount > dtorsBefore);

    if (failures == 0)
        std::printf("test_widget_list_shop: all checks passed\n");
    return failures ? 1 : 0;
}
