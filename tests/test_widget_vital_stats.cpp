// Host tests for CWidgetVitalStats (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; FindPlayerPed/Vehicle and gString (not yet
// reversed, weak-inert stubs in collision_stubs.cpp) are strong.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/HUD/WidgetVitalStats.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- layouts matching the asm-labelled externals ------------------
struct PlayerInfo {
    void* pPed;
    uint8 pad08[0x1D8 - 0x08];
};
struct Ped {
    uint8 pad000[0x538];
    void* m_pPedIntelligence;
    uint8 pad540[0x730 - 0x540];
    struct WeaponSlot {
        int32 m_eWeaponType;
        uint8 pad04[32 - 4];
    } m_WeaponSlots[13];
    uint8 pad8D0[0x8DC - 0x8D0];
    int8 m_nCurrentWeapon;
};
struct Vehicle {
    uint8 pad000[0x738];
    int32 m_vehicleType;
};

// ---- stub control state -------------------------------------------
static uint32 g_ctorFlags;
static int32 g_ctorMapping;
static int g_baseUpdateCount, g_manageAlphaCount;
static void* g_ped;
static void* g_vehicle;
static int g_findPedCount, g_findVehicleCount;
static void* g_swimTask;
static float g_statValues[512];
static int32 g_statArgs[32];
static int g_statArgCount;
static int32 g_skillStat = 80;
static int32 g_skillWeaponArg;
static float g_fontHeight = 10.0f;
static float g_stringWidths[16];
static int g_stringWidthCount, g_stringWidthIndex;
static char g_textKeys[32][32];
static int g_textKeyCount;
static uint16 g_gxt[64];
static float g_printX[32], g_printY[32];
static char g_printKeys[32][32];
static int g_printCount;
static int g_renderCount;
static CRect g_drawRects[4];
static CRGBA g_drawRectColors[4][4];
static int g_drawRectCount;
static float g_scales[16];
static int g_scaleCount;
static float g_wrapx;
static int g_orientations[8], g_orientationCount;
static int g_fontStyles[8], g_fontStyleCount;
static CRGBA g_color, g_dropColor;
struct Bar {
    float x, y;
    uint16 width;
    uint8 height;
    float percentage;
    int8 progressAdd;
    uint8 drawPercentage, drawBorder;
    CRGBA c1, c2;
};
static Bar g_bars[8];
static int g_barCount;

static void ResetLog() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_findPedCount = g_findVehicleCount = 0;
    g_statArgCount = 0;
    g_stringWidthCount = g_stringWidthIndex = 0;
    g_textKeyCount = 0;
    g_printCount = 0;
    g_renderCount = 0;
    g_drawRectCount = 0;
    g_scaleCount = 0;
    g_orientationCount = g_fontStyleCount = 0;
    g_barCount = 0;
    for (int i = 0; i < 16; i++)
        g_stringWidths[i] = 100.0f;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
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
WEAK void CWidget::Visualize() {}

WEAK void CFont::SetFontStyle(uint8 s) {
    if (g_fontStyleCount < 8)
        g_fontStyles[g_fontStyleCount++] = s;
}
WEAK void CFont::SetOrientation(uint8 o) {
    if (g_orientationCount < 8)
        g_orientations[g_orientationCount++] = o;
}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetScale(float scale) {
    if (g_scaleCount < 16)
        g_scales[g_scaleCount++] = scale;
}
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetColor(CRGBA colour) { g_color = colour; }
WEAK void CFont::SetDropColor(CRGBA colour) { g_dropColor = colour; }
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    if (g_printCount >= 32)
        return;
    g_printX[g_printCount] = x;
    g_printY[g_printCount] = y;
    int i = 0;
    while (text[i] && i < 31) {
        g_printKeys[g_printCount][i] = (char)text[i];
        i++;
    }
    g_printKeys[g_printCount][i] = 0;
    g_printCount++;
}

// ---- weak stubs: asm-labelled externals, already reversed ---------
WEAK char g_theText[16] asm("TheText");
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    if (g_textKeyCount < 32) {
        std::strncpy(g_textKeys[g_textKeyCount], key, 31);
        g_textKeys[g_textKeyCount][31] = 0;
        g_textKeyCount++;
    }
    int i = 0;
    while (key[i] && i < 63) {
        g_gxt[i] = (uint8)key[i];
        i++;
    }
    g_gxt[i] = 0;
    return g_gxt;
}
WEAK PlayerInfo g_players[2] asm("_ZN6CWorld7PlayersE");
WEAK uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
WEAK uint8 g_currentDay asm("_ZN6CClock10CurrentDayE");
WEAK float g_statReactionValue[59]
    asm("_ZN6CStats17StatReactionValueE");
WEAK float GetStatValueStub(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt");
WEAK float GetStatValueStub(uint16 stat) {
    if (g_statArgCount < 32)
        g_statArgs[g_statArgCount++] = stat;
    return stat < 512 ? g_statValues[stat] : 0.0f;
}
WEAK int32 GetSkillStatIndexStub(int32 weaponType)
    asm("_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType");
WEAK int32 GetSkillStatIndexStub(int32 weaponType) {
    g_skillWeaponArg = weaponType;
    return g_skillStat;
}
WEAK void* GetTaskSwimStub(void const*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
WEAK void* GetTaskSwimStub(void const*) { return g_swimTask; }
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8 whole, uint8) {
    CHECK(whole == 1);
    float w = g_stringWidths[g_stringWidthIndex < 16
                                 ? g_stringWidthIndex
                                 : 15];
    g_stringWidthIndex++;
    g_stringWidthCount++;
    return w;
}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool) { return g_fontHeight; }
WEAK void FontRenderFontBufferStub()
    asm("_ZN5CFont16RenderFontBufferEv");
WEAK void FontRenderFontBufferStub() { g_renderCount++; }
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    if (g_drawRectCount >= 4)
        return;
    g_drawRects[g_drawRectCount] = rect;
    g_drawRectColors[g_drawRectCount][0] = c1;
    g_drawRectColors[g_drawRectCount][1] = c2;
    g_drawRectColors[g_drawRectCount][2] = c3;
    g_drawRectColors[g_drawRectCount][3] = c4;
    g_drawRectCount++;
}
WEAK void DrawBarChartStub(float x, float y, uint16 width,
                           uint8 height, float percentage,
                           int8 progressAdd, uint8 drawPercentage,
                           uint8 drawBorder, CRGBA c1, CRGBA c2)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
WEAK void DrawBarChartStub(float x, float y, uint16 width,
                           uint8 height, float percentage,
                           int8 progressAdd, uint8 drawPercentage,
                           uint8 drawBorder, CRGBA c1, CRGBA c2) {
    if (g_barCount >= 8)
        return;
    Bar& b = g_bars[g_barCount++];
    b.x = x;
    b.y = y;
    b.width = width;
    b.height = height;
    b.percentage = percentage;
    b.progressAdd = progressAdd;
    b.drawPercentage = drawPercentage;
    b.drawBorder = drawBorder;
    b.c1 = c1;
    b.c2 = c2;
}

// ---- strong stubs: not yet reversed (weak-inert in collision) -----
void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerPedStub(int32) {
    g_findPedCount++;
    return g_ped;
}
void* FindPlayerVehicleStub(int32, bool)
    asm("_Z17FindPlayerVehicleib");
void* FindPlayerVehicleStub(int32, bool) {
    g_findVehicleCount++;
    return g_vehicle;
}
char g_gString[0x160] asm("gString");

static Ped g_pedObj;
static Vehicle g_vehicleObj;
static int g_swimObj;

static void SetupDefault(CWidgetVitalStats& w) {
    std::memset(&g_pedObj, 0, sizeof(g_pedObj));
    std::memset(&g_vehicleObj, 0, sizeof(g_vehicleObj));
    g_pedObj.m_pPedIntelligence = &g_pedObj;
    g_ped = &g_pedObj;
    g_vehicle = nullptr;
    g_swimTask = nullptr;
    g_players[0].pPed = &g_pedObj;
    g_players[1].pPed = nullptr;
    g_playerInFocus = 0;
    g_currentDay = 3;
    for (int i = 0; i < 512; i++)
        g_statValues[i] = (float)i * 10.0f;
    w.m_RectScreen = CRect(100.0f, 300.0f, 500.0f, 100.0f);
    w.m_Color.a = 200;
}

int main() {
    WidgetPosition pos(0.0f, 0.0f, 1.0f, 1.0f);
    CWidgetVitalStats w(nullptr, pos);

    // Ctor: flags 0, mapping unknown, fade rate 2048.
    CHECK(g_ctorFlags == 0);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK_F(w.m_fFadeRate, 2048.0f);
    CHECK(std::strcmp(w.GetName(), "Vital Stats") == 0);

    // Update: base Update + ManageAlpha.
    ResetLog();
    w.Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);

    // Draw alpha 0: no-op, not even FindPlayerPed.
    SetupDefault(w);
    w.m_Color.a = 0;
    ResetLog();
    w.Draw();
    CHECK(g_findPedCount == 0 && g_drawRectCount == 0 &&
          g_printCount == 0 && g_barCount == 0);

    // Default: unarmed, on foot, not swimming -> 5 rows.
    SetupDefault(w);
    ResetLog();
    w.Draw();
    CHECK(g_findPedCount == 2); // null check + unchecked re-call
    CHECK(g_findVehicleCount == 1);
    CHECK(g_drawRectCount == 2);
    // Header panel: headerBottom = 100 + 200*0.2 = 140;
    // alpha 200 -> 94 / 172 truncated.
    CHECK_F(g_drawRects[0].left, 100.0f);
    CHECK_F(g_drawRects[0].top, 140.0f);
    CHECK_F(g_drawRects[0].right, 500.0f);
    CHECK_F(g_drawRects[0].bottom, 100.0f);
    CHECK(g_drawRectColors[0][0].a == 94 &&
          g_drawRectColors[0][1].a == 94 &&
          g_drawRectColors[0][2].a == 172 &&
          g_drawRectColors[0][3].a == 172);
    // Rows panel: rowsTop 142, rowsBottom 142 + 5/6*200.
    CHECK_F(g_drawRects[1].top, 308.67f);
    CHECK_F(g_drawRects[1].bottom, 142.0f);
    CHECK(g_drawRectColors[1][0].a == 94 &&
          g_drawRectColors[1][1].a == 172 &&
          g_drawRectColors[1][3].a == 172);
    // Title + day: inset 12.5, y = 120 - 10/2 = 115.
    CHECK(g_printCount == 7); // title, day, 5 rows
    CHECK(std::strcmp(g_printKeys[0], "FEH_STA") == 0);
    CHECK_F(g_printX[0], 112.5f);
    CHECK_F(g_printY[0], 115.0f);
    CHECK(std::strcmp(g_printKeys[1], "DAY_3") == 0);
    CHECK(std::strcmp(g_gString, "DAY_3") == 0);
    CHECK_F(g_printX[1], 487.5f);
    CHECK_F(g_printY[1], 115.0f);
    CHECK(g_renderCount == 2); // none after the rows (quirk)
    CHECK(g_fontStyleCount == 2 && g_fontStyles[0] == 0 &&
          g_fontStyles[1] == 2);
    CHECK(g_orientationCount == 3 && g_orientations[0] == 1 &&
          g_orientations[1] == 2 && g_orientations[2] == 1);
    CHECK(g_color.r == 255 && g_color.a == 200);
    CHECK(g_dropColor.r == 0 && g_dropColor.a == 200);
    // Scales: title 40*0.035, day 40*0.0275, rows 28.333*0.04.
    CHECK(g_scaleCount == 3);
    CHECK_F(g_scales[0], 1.4f);
    CHECK_F(g_scales[1], 1.1f);
    CHECK_F(g_scales[2], 1.1333f);
    CHECK_F(g_wrapx, 300.0f);
    // Rows: labels/stats in order, bar geometry, percentages.
    const char* wantLabels[5] = {"STAT068", "STAT022", "STAT023",
                                 "STAT021", "STAT025"};
    const int wantStats[5] = {64, 22, 23, 21, 25};
    CHECK(g_barCount == 5);
    for (int i = 0; i < 5; i++) {
        CHECK(std::strcmp(g_printKeys[2 + i], wantLabels[i]) == 0);
        CHECK(g_statArgs[i] == wantStats[i]);
        CHECK_F(g_printX[2 + i], 112.5f);
        CHECK_F(g_printY[2 + i], 163.67f + 28.333f * i);
        CHECK_F(g_bars[i].x, 318.0f);
        CHECK_F(g_bars[i].y, (float)(int)(g_printY[2 + i] + 2.0f));
        CHECK(g_bars[i].width == 165);
        CHECK(g_bars[i].height == 8);
        CHECK_F(g_bars[i].percentage, (float)wantStats[i]);
        CHECK(g_bars[i].progressAdd == 0 &&
              g_bars[i].drawPercentage == 0 &&
              g_bars[i].drawBorder == 1);
        CHECK(g_bars[i].c1.r == 200 && g_bars[i].c1.a == 200);
        CHECK(g_bars[i].c2.a == 0);
    }

    // Swimming: 6 rows, last is STAT225/225.
    SetupDefault(w);
    g_swimTask = &g_swimObj;
    ResetLog();
    w.Draw();
    CHECK(g_barCount == 6);
    CHECK(std::strcmp(g_printKeys[7], "STAT225") == 0);
    CHECK(g_statArgs[5] == 225);
    CHECK_F(g_drawRects[1].top, 342.0f);

    // Weapon skill row: type 30, skill stat 80.
    SetupDefault(w);
    g_pedObj.m_nCurrentWeapon = 2;
    g_pedObj.m_WeaponSlots[2].m_eWeaponType = 30;
    g_statReactionValue[80 - 23] = 10.0f;
    g_statReactionValue[80 - 57] = 20.0f;
    g_statValues[80] = 500.0f;
    ResetLog();
    w.Draw();
    CHECK(g_barCount == 6);
    CHECK(std::strcmp(g_printKeys[7], "CURWSKL") == 0);
    CHECK(g_skillWeaponArg == 30);
    // level = floor((20*0.1 + 500) / 200) = 2;
    // percentage = 200/1000 * 2 * 100 = 40.
    CHECK_F(g_bars[5].percentage, 40.0f);
    // Value over 999: full bar.
    g_statValues[80] = 1500.0f;
    ResetLog();
    w.Draw();
    CHECK_F(g_bars[5].percentage, 100.0f);
    // Type 32 remapped to 28 before GetSkillStatIndex.
    g_pedObj.m_WeaponSlots[2].m_eWeaponType = 32;
    ResetLog();
    w.Draw();
    CHECK(g_skillWeaponArg == 28);
    CHECK(g_barCount == 6);
    // Type 21 (below 22): back to 5 rows.
    g_pedObj.m_WeaponSlots[2].m_eWeaponType = 21;
    ResetLog();
    w.Draw();
    CHECK(g_barCount == 5);

    // No ped: FindPlayerPed called once, 5 rows.
    SetupDefault(w);
    g_ped = nullptr;
    ResetLog();
    w.Draw();
    CHECK(g_findPedCount == 1);
    CHECK(g_barCount == 5);

    // Vehicle types replace row 1 label/stat, with the original
    // repeated FindPlayerVehicle calls.
    struct VehCase {
        int32 type;
        const char* label;
        int32 stat;
        int calls;
    };
    const VehCase vehCases[] = {
        {4, "STAT223", 223, 2}, {3, "STAT223", 223, 3},
        {9, "STAT229", 229, 4}, {10, "STAT230", 230, 5},
        {7, "STAT160", 160, 5},
    };
    for (const VehCase& c : vehCases) {
        SetupDefault(w);
        g_vehicle = &g_vehicleObj;
        g_vehicleObj.m_vehicleType = c.type;
        ResetLog();
        w.Draw();
        CHECK(g_findVehicleCount == c.calls);
        CHECK(std::strcmp(g_printKeys[3], c.label) == 0);
        CHECK(g_statArgs[1] == c.stat);
    }

    // Label scale only shrinks, cumulatively (quirk): widths
    // 375 then 375 against half-width 187.5 halve it twice.
    SetupDefault(w);
    ResetLog();
    g_stringWidths[0] = 375.0f;
    g_stringWidths[1] = 375.0f;
    w.Draw();
    CHECK(g_scaleCount == 5);
    CHECK_F(g_scales[2], 1.1333f);
    CHECK_F(g_scales[3], 0.5667f);
    CHECK_F(g_scales[4], 0.2833f);

    if (failures == 0)
        std::printf("test_widget_vital_stats: all checks passed\n");
    return failures ? 1 : 0;
}
