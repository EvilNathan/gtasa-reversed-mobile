// Host tests for CWidgetPlayerInfo (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetPlayerInfo.h"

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

// ---- stub control state -------------------------------------------
static bool g_implements, g_replaces, g_justPressed, g_use360;
static bool g_baseSwipedLeft, g_baseSwipedRight, g_released;
static bool g_frenzy, g_shootable = true;
static int32 g_inputType, g_gammaLast, g_gammaCount;
static int g_baseUpdateCount, g_manageAlphaCount;
static int g_barCount, g_spriteDrawCount, g_printCount;
static int g_renderStateCount, g_textureReadCount;
static int g_holdDrawCount, g_helpIconCount, g_xluCount;
static float g_barX, g_barY, g_barPercent;
static int g_barWidth, g_barHeight;
static CRGBA g_barColour, g_spriteColour, g_fontColour;
static CRect g_spriteRect;
static float g_fontScale, g_touchX;
static char g_printed[8][64];
static char g_setTextureName[64], g_holdName[64];
static void* g_texture; // null = RwTextureRead fails
static float g_statValue = 500.0f, g_modifier = 100.0f;
static int32 g_weaponInfoField0, g_weaponInfoField14 = 2;
static int32 g_weaponModelId;
static uint16 g_clipSize = 30;
alignas(8) static uint8 g_holdStorage[1400];
alignas(8) static uint8 g_ped[0x900], g_ped2[0x900];
alignas(8) static uint8 g_playerData[0xD8];
alignas(8) static uint8 g_wanted[0x40];
static char g_modelName[64] = "ak47";
alignas(8) static uint8 g_modelInfo[0x40];
static void* g_engineTable[0x50];
static int g_engineCallbackCount;
static void EngineCallback(char*) { g_engineCallbackCount++; }

template <typename T> static T& At(void* base, int32 off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static void ToGxt(char const* ascii, uint16* out) {
    int i = 0;
    while (ascii[i]) {
        out[i] = (uint8)ascii[i];
        i++;
    }
    out[i] = 0;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK void CSprite2d::SetTexture(char*) {}
WEAK void CSprite2d::DrawRect(CRect const&, CRGBA const&) {}
WEAK void CSprite2d::DrawCircleAtNearClip(CVector2D const&, float,
                                          CRGBA const&, int32) {}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_RectScreen(0.0f, 100.0f, 200.0f, 0.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 200),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {}
WEAK CWidget::~CWidget() {}
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetTexture(CSprite2d&, char* name, bool) {
    std::strncpy(g_setTextureName, name, sizeof(g_setTextureName) - 1);
}
WEAK void CWidget::CreateHoldEffect(char const* name, bool, CRGBA,
                                    bool) {
    std::strncpy(g_holdName, name, sizeof(g_holdName) - 1);
    m_pHoldEffect =
        reinterpret_cast<CHoldEffect*>(g_holdStorage);
    m_pHoldEffect->m_fProgress = 1.0f;
}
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
WEAK bool CWidget::IsReleased(CVector2D*) { return g_released; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return g_baseSwipedLeft; }
WEAK bool CWidget::IsSwipedRight() { return g_baseSwipedRight; }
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
WEAK float CWidget::SWIPE_DISTANCE = 10.0f;
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
WEAK CVector2D CWidget::m_vecTouchAnchor[4];
WEAK double CWidget::m_fElapsedTime = 0.0;

WEAK CWidget* CTouchInterface::m_pWidgets[190];
WEAK TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() {
    return nullptr;
}
WEAK void CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*) {}
WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return CVector2D(g_touchX, 0.0f);
}
WEAK bool CTouchInterface::IsTouchDown(int32) { return false; }

WEAK bool CHID::Implements(HIDMapping) { return g_implements; }
WEAK bool CHID::Replaces(HIDMapping) { return g_replaces; }
WEAK bool CHID::IsPressed(HIDMapping, float*) { return false; }
WEAK bool CHID::IsReleased(HIDMapping) { return false; }
WEAK bool CHID::IsDoubleTapped(HIDMapping) { return false; }
WEAK void CHID::DrawHelpIcon(char const*, HIDMapping, float, float,
                             float, int32, bool) {
    g_helpIconCount++;
}

WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetWrapx(float) {}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void CFont::SetOrientation(uint8) {}
WEAK void CFont::SetCentreSize(float) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetColor(CRGBA colour) { g_fontColour = colour; }
WEAK void CFont::SetDropColor(CRGBA) {}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::PrintString(float, float, uint16* text) {
    if (g_printCount < 8) {
        int i = 0;
        while (text[i] && i < 63) {
            g_printed[g_printCount][i] = (char)text[i];
            i++;
        }
        g_printed[g_printCount][i] = 0;
    }
    g_printCount++;
}

// ---- weak stubs: asm-labelled externals ---------------------------
WEAK void GammaSetStub(uint8 on) asm("_Z12emu_GammaSeth");
WEAK void GammaSetStub(uint8 on) {
    g_gammaLast = on;
    g_gammaCount++;
}
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) { return g_ped; }
WEAK void* FindPlayerWantedStub(int32) asm("_Z16FindPlayerWantedi");
WEAK void* FindPlayerWantedStub(int32) { return g_wanted; }
WEAK int32 FindSlotStub(void*)
    asm("_ZN6CWorld28FindPlayerSlotWithPedPointerEPv");
WEAK int32 FindSlotStub(void*) { return 0; }
WEAK bool FrenzyStub() asm("_ZN7CDarkel13FrenzyOnGoingEv");
WEAK bool FrenzyStub() { return g_frenzy; }
WEAK bool ShootableStub(void*) asm("_ZN4CPed14IsPedShootableEv");
WEAK bool ShootableStub(void*) { return g_shootable; }
WEAK int32 WeaponSkillStub(void*) asm("_ZN4CPed14GetWeaponSkillEv");
WEAK int32 WeaponSkillStub(void*) { return 1; }
WEAK void* TaskJetPackStub(void const*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
WEAK void* TaskJetPackStub(void const*) { return nullptr; }
WEAK void* TaskSwimStub(void const*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
WEAK void* TaskSwimStub(void const*) { return nullptr; }
alignas(8) static uint8 g_weaponInfo[0x40];
WEAK void* WeaponInfoStub(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
WEAK void* WeaponInfoStub(int32, int8) {
    At<int32>(g_weaponInfo, 0) = g_weaponInfoField0;
    At<int32>(g_weaponInfo, 0xC) = g_weaponModelId;
    At<int32>(g_weaponInfo, 0x14) = g_weaponInfoField14;
    At<uint16>(g_weaponInfo, 0x20) = g_clipSize;
    return g_weaponInfo;
}
WEAK float StatValueStub(uint16) asm("_ZN6CStats12GetStatValueEt");
WEAK float StatValueStub(uint16) { return g_statValue; }
WEAK float ModifierStub(int32)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
WEAK float ModifierStub(int32) { return g_modifier; }
WEAK bool Use360Stub() asm("_ZN4CHID27Use360ClassicVitalStatsHackEv");
WEAK bool Use360Stub() { return g_use360; }
WEAK bool JustPressedStub(HIDMapping)
    asm("_ZN4CHID13IsJustPressedE10HIDMapping");
WEAK bool JustPressedStub(HIDMapping) { return g_justPressed; }
WEAK int32 InputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 InputTypeStub() { return g_inputType; }
WEAK void RightJustifyStub(float)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void RightJustifyStub(float) {}
WEAK void DropShadowStub(int8)
    asm("_ZN5CFont21SetDropShadowPositionEa");
WEAK void DropShadowStub(int8) {}
WEAK float FontHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontHeightStub(bool) { return 10.0f * g_fontScale; }
WEAK float StringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float StringWidthStub(uint16*, uint8, uint8) { return 10.0f; }
WEAK void RenderFontBufferStub() asm("_ZN5CFont16RenderFontBufferEv");
WEAK void RenderFontBufferStub() {}
WEAK void SpriteDrawStub(CSprite2d*, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d*, CRect const& rect,
                         CRGBA const& colour) {
    g_spriteDrawCount++;
    g_spriteRect = rect;
    g_spriteColour = colour;
}
WEAK void BarChartStub(float x, float y, uint16 width, uint8 height,
                       float percentage, int8, uint8, uint8,
                       CRGBA colour1, CRGBA)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
WEAK void BarChartStub(float x, float y, uint16 width, uint8 height,
                       float percentage, int8, uint8, uint8,
                       CRGBA colour1, CRGBA) {
    g_barCount++;
    g_barX = x;
    g_barY = y;
    g_barWidth = width;
    g_barHeight = height;
    g_barPercent = percentage;
    g_barColour = colour1;
}
WEAK void HoldDrawStub(void*) asm("_ZN11CHoldEffect4DrawEv");
WEAK void HoldDrawStub(void*) { g_holdDrawCount++; }
WEAK CRGBA HudRgbStub(void*, uint8 index, uint8 alpha)
    asm("_ZN11CHudColours6GetRGBEhh");
WEAK CRGBA HudRgbStub(void*, uint8 index, uint8 alpha) {
    return CRGBA(index, 0, 0, alpha);
}
WEAK void AsciiStub(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
WEAK void AsciiStub(char const* ascii, uint16* gxt) {
    ToGxt(ascii, gxt);
}
WEAK int32 RenderStateStub(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
WEAK int32 RenderStateStub(int32, void*) {
    g_renderStateCount++;
    return 0;
}
WEAK void* TextureReadStub(char const*, char const*)
    asm("_Z13RwTextureReadPKcS0_");
WEAK void* TextureReadStub(char const*, char const*) {
    g_textureReadCount++;
    return g_texture;
}
WEAK void* GetDatabaseStub(char const*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
WEAK void* GetDatabaseStub(char const*) { return nullptr; }
WEAK void RegisterStub(void*)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
WEAK void RegisterStub(void*) {}
WEAK void XluStub(float, float, float, float, float, uint8, uint8,
                  uint8, int16, float, uint8, uint8, uint8, float,
                  float)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
WEAK void XluStub(float, float, float, float, float, uint8, uint8,
                  uint8, int16, float, uint8, uint8, uint8, float,
                  float) {
    g_xluCount++;
}

// ---- weak globals ---------------------------------------------------
WEAK uint8 PlayersStub[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
WEAK uint8 PlayerInFocusStub asm("_ZN6CWorld13PlayerInFocusE");
WEAK char HudColourStub[64] asm("HudColour");
WEAK char gStringStub[256] asm("gString");
WEAK uint16 gGxtStringStub[400] asm("gGxtString");
WEAK uint8 MenuManagerStub[0x100] asm("FrontEndMenuManager");
WEAK uint8 DisplayHudStub asm("_ZN11CTheScripts11bDisplayHudE");
WEAK uint8 TheCameraStub[0x900] asm("TheCamera");
WEAK uint16 ItemToFlashStub asm("_ZN4CHud13m_ItemToFlashE");
WEAK uint32 TimeStub asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK float AspectStub asm("_ZN5CDraw15ms_fAspectRatioE");
WEAK uint8 HoursStub asm("_ZN6CClock18ms_nGameClockHoursE");
WEAK uint8 MinutesStub asm("_ZN6CClock20ms_nGameClockMinutesE");
WEAK uint8 EfigsStub asm("_ZN5CFont18UsingEFIGSLanguageE");
WEAK void* ModelPtrsStub[64] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK void* RwEngineStub asm("RwEngineInstance");
WEAK CSprite2d HudSpritesStub[6] asm("_ZN4CHud7SpritesE");
WEAK uint8 SettingsStub[0x400] asm("_ZN14MobileSettings8settingsE");
WEAK uint8 MobileMenuStub[0x100] asm("gMobileMenu");
WEAK uint8 UserPauseStub asm("_ZN6CTimer11m_UserPauseE");
WEAK uint8 CodePauseStub asm("_ZN6CTimer11m_CodePauseE");
WEAK uint8 TakePhotoStub asm("_ZN7CWeapon13ms_bTakePhotoE");
WEAK int32 CineyStub asm("gbCineyCamProcessedOnFrame");
WEAK int32 FrameCounterStub asm("_ZN6CTimer14m_FrameCounterE");
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalType RsGlobalStub asm("RsGlobal") = {{}, 640, 448};

static void SetupWorld() {
    std::memset(PlayersStub, 0, sizeof(PlayersStub));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_ped2, 0, sizeof(g_ped2));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    At<void*>(PlayersStub, 0) = g_ped;
    At<int32>(PlayersStub, 0xF4) = 12345;  // DisplayScore
    At<uint8>(PlayersStub, 0x18B) = 100;   // MaxHealth
    At<uint8>(PlayersStub, 0x18C) = 150;   // MaxArmour
    At<void*>(g_ped, 0x538) = g_ped;       // intelligence (dummy)
    At<void*>(g_ped, 0x540) = g_playerData;
    At<float>(g_ped, 0x6AC) = 50.0f;      // health
    At<float>(g_ped, 0x6B4) = 75.0f;      // armour
    At<int8>(g_ped, 0x8DC) = 0;            // current weapon slot
    At<int32>(g_ped, 0x730) = 22;          // weapon type
    At<int32>(g_ped, 0x738) = 10;          // ammo in clip
    At<int32>(g_ped, 0x73C) = 110;         // ammo total
    At<float>(g_playerData, 0x58) = 100.0f; // breath = modifier
    MenuManagerStub[0x19] = 1;
    DisplayHudStub = 1;
    AspectStub = 1.5f;
    TimeStub = 100000; // % 350 = 250, flash on
    HoursStub = 9;
    MinutesStub = 5;
    std::memcpy(g_modelInfo + 0xC, g_modelName,
                std::strlen(g_modelName) + 1);
    for (int i = 0; i < 64; i++)
        ModelPtrsStub[i] = g_modelInfo;
    g_engineTable[0x228 / 8] =
        reinterpret_cast<void*>(&EngineCallback);
    RwEngineStub = g_engineTable;
    FrameCounterStub = 7;
    CineyStub = 3;
    HudColourStub[0x1C] = 100;
    HudColourStub[0x1D] = 50;
    HudColourStub[0x1E] = 25;
}

int main() {
    SetupWorld();
    CWidgetPlayerInfo w("tex", WidgetPosition(0, 0, 100, 50));
    CHECK(w.m_nFlags == 0x402);
    CHECK(w.m_HIDMapping == HID_MAPPING_VITAL_STATS);
    CHECK_F(w.m_fHoldEffectPeriod, 0.5f);
    CHECK(std::strcmp(w.GetName(), "PlayerInfo") == 0);
    CHECK(std::strcmp(g_setTextureName, "SwipeArrow") == 0);
    CHECK(std::strcmp(g_holdName, "SquareTick") == 0);
    CHECK_F(w.m_RectWeapon.left, 1000000.0f); // CRect default

    // Update: weapon rect + hold rect + alt mode.
    w.m_fTapHoldTime = 0.6f;
    w.Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    CHECK_F(w.m_RectWeapon.left, 120.0f);
    CHECK_F(w.m_RectWeapon.top, 180.0f);
    CHECK_F(w.m_RectWeapon.right, 200.0f);
    CHECK_F(w.m_RectWeapon.bottom, 100.0f);
    CHECK_F(w.m_pHoldEffect->m_RectScreen.left, 160.0f - 41.6f);
    CHECK_F(w.m_pHoldEffect->m_fProgress, 0.0f); // tap >= 0.5
    CHECK(!w.m_bAltDrawingMode);
    CWidgetPlayerInfo wager("t", WidgetPosition(0, 0, 1, 1));
    wager.m_bEnabled = true;
    CTouchInterface::m_pWidgets[180] = &wager;
    w.Update();
    CHECK(w.m_bAltDrawingMode);
    CTouchInterface::m_pWidgets[180] = nullptr;
    AspectStub = 2.0f; // wide: fraction 0.35
    w.Update();
    CHECK_F(w.m_RectWeapon.left, 130.0f);
    AspectStub = 1.5f;
    w.Update();

    // CoordsAreInsideWidget: weapon rect, padded ignored.
    CHECK(w.CoordsAreInsideWidget(CVector2D(121, 100), false));
    CHECK(w.CoordsAreInsideWidget(CVector2D(200, 180), true));
    CHECK(!w.CoordsAreInsideWidget(CVector2D(119, 140), true));
    CHECK(!w.CoordsAreInsideWidget(CVector2D(160, 99), false));

    // IsHeldDown quirk: Implements result ignored.
    g_implements = false;
    CHECK(w.IsHeldDown());
    w.m_fTapHoldTime = 0.4f;
    CHECK(!w.IsHeldDown());

    // Swipes: HID paths and base fallback.
    g_replaces = true;
    g_justPressed = true;
    CHECK(w.IsSwipedLeft() && w.IsSwipedRight());
    g_replaces = false;
    g_implements = true;
    CHECK(w.IsSwipedLeft());
    g_justPressed = false;
    g_baseSwipedLeft = true;
    CHECK(w.IsSwipedLeft());
    g_baseSwipedLeft = false;
    g_inputType = 0;
    g_released = true; // release counts as swipe-right (quirk)
    CHECK(w.IsSwipedRight());
    g_inputType = 1;
    g_baseSwipedRight = true;
    CHECK(w.IsSwipedRight());
    g_baseSwipedRight = false;
    g_released = false;
    g_implements = false;

    // PassesDisplayConditions.
    CHECK(w.PassesDisplayConditions());
    DisplayHudStub = 0;
    CHECK(!w.PassesDisplayConditions());
    DisplayHudStub = 1;
    TakePhotoStub = 1;
    CHECK(!w.PassesDisplayConditions());
    TakePhotoStub = 0;
    TheCameraStub[0x43] = 1; // widescreen
    CHECK(!w.PassesDisplayConditions());
    TheCameraStub[0x43] = 0;
    At<int32>(SettingsStub, 0x380) = 1; // DebugCam + pause
    UserPauseStub = 1;
    w.m_nFrameCount = 5;
    CHECK(!w.PassesDisplayConditions());
    w.m_nFrameCount = 6;
    CHECK(w.PassesDisplayConditions());
    At<int32>(SettingsStub, 0x380) = 0;
    UserPauseStub = 0;

    // Bars.
    g_barCount = 0;
    w.RenderHealthBar(0, 45.5f);
    CHECK(g_barCount == 1);
    CHECK(g_barWidth == 55);  // 0.5 * 200 * 0.55
    CHECK(g_barHeight == 9);  // 100 * 0.095 trunc
    CHECK_F(g_barX, 55.0f);   // 110 - 55
    CHECK_F(g_barY, 45.0f);
    CHECK_F(g_barPercent, 50.0f);
    ItemToFlashStub = 4;
    TimeStub = 100100; // % 350 = 0, flash off
    w.RenderHealthBar(0, 45.5f);
    CHECK(g_barCount == 1);
    ItemToFlashStub = 0;
    At<float>(g_ped, 0x6AC) = 5.0f; // low health flashes
    w.RenderHealthBar(0, 45.5f);
    CHECK(g_barCount == 1);
    At<float>(g_ped, 0x6AC) = 50.0f;
    TimeStub = 100000;
    w.RenderArmorBar(0, 56.5f);
    CHECK(g_barCount == 2);
    CHECK(g_barWidth == 110); // 150/150 * 200 * 0.55
    CHECK_F(g_barPercent, 50.0f);
    At<float>(g_ped, 0x6B4) = 0.0f;
    w.RenderArmorBar(0, 56.5f);
    CHECK(g_barCount == 2); // hidden at armour <= 1
    ItemToFlashStub = 3;    // flashing draws anyway (quirk)
    w.RenderArmorBar(0, 56.5f);
    CHECK(g_barCount == 3);
    ItemToFlashStub = 0;
    At<float>(g_ped, 0x6B4) = 75.0f;
    At<float>(g_playerData, 0x58) = 50.0f;
    w.RenderBreathBar(0, 67.5f);
    CHECK(g_barCount == 4);
    CHECK_F(g_barX, 0.0f); // breath starts at screen left
    CHECK_F(g_barPercent, 50.0f);
    CHECK(g_barColour.r == 0x89 && g_barColour.g == 0xA2);
    At<float>(g_playerData, 0x58) = 100.0f;

    // DrawAmmo.
    g_printCount = 0;
    w.DrawAmmo(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
               200.0f);
    CHECK(g_printCount == 1);
    CHECK(std::strcmp(g_printed[0], "100-10") == 0);
    At<int32>(g_ped, 0x730) = 37; // counts in tens
    w.DrawAmmo(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
               200.0f);
    CHECK(std::strcmp(g_printed[1], "10-1") == 0);
    At<int32>(g_ped, 0x730) = 0; // hidden type
    w.DrawAmmo(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
               200.0f);
    CHECK(g_printCount == 2);
    At<int32>(g_ped, 0x730) = 22;
    At<int32>(g_ped, 0x73C) = 20000; // reserve >= 9999 hides
    w.DrawAmmo(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
               200.0f);
    CHECK(g_printCount == 2);
    At<int32>(g_ped, 0x73C) = 110;
    g_clipSize = 1000; // total only
    w.DrawAmmo(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
               200.0f);
    CHECK(std::strcmp(g_printed[2], "110") == 0);
    g_clipSize = 30;

    // DrawWeaponIcon: no model -> HUD sprite; model -> texture.
    g_weaponModelId = 0;
    g_spriteDrawCount = 0;
    w.DrawWeaponIcon(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
                     200.0f);
    CHECK(g_spriteDrawCount == 1);
    g_weaponModelId = 5;
    static uint8 fakeTexture[16];
    g_texture = fakeTexture;
    g_xluCount = 0;
    w.DrawWeaponIcon(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
                     200.0f);
    CHECK(g_xluCount == 1);
    g_texture = nullptr; // fails twice, engine callback between
    g_engineCallbackCount = 0;
    g_textureReadCount = 0;
    w.DrawWeaponIcon(reinterpret_cast<CPed*>(g_ped), w.m_RectWeapon,
                     200.0f);
    CHECK(g_textureReadCount == 2 && g_engineCallbackCount == 1);
    CHECK(g_xluCount == 1);
    g_weaponModelId = 0;

    // DrawWanted: first frame after change draws nothing.
    At<int32>(g_wanted, 0x2C) = 3;
    At<uint32>(g_wanted, 0xC) = 0;
    w.m_LastWanted = 0;
    g_printCount = 0;
    w.DrawWanted();
    CHECK(g_printCount == 0 && w.m_LastWanted == 3);
    w.DrawWanted();
    CHECK(g_printCount == 6); // 3 lit + 3 dim
    CHECK(std::strcmp(g_printed[0], "]") == 0);

    // DrawHelpIcon: HID path vs weapon icon.
    g_implements = true;
    g_helpIconCount = 0;
    w.DrawHelpIcon("x", 0, 0, 10, 255);
    CHECK(g_helpIconCount == 1);
    g_implements = false;
    g_spriteDrawCount = 0;
    w.DrawHelpIcon("x", 0, 0, 10, 255);
    CHECK(g_spriteDrawCount == 1);

    // Full Draw.
    At<int32>(g_wanted, 0x2C) = 0;
    w.m_LastWanted = 0;
    w.m_bAltDrawingMode = false;
    g_printCount = 0;
    g_barCount = 0;
    g_gammaCount = 0;
    w.Draw();
    CHECK(g_gammaLast == 0 && g_gammaCount == 2);
    CHECK(std::strcmp(g_printed[0], "09:05") == 0);
    CHECK(std::strcmp(g_printed[1], "$12345") == 0);
    CHECK(g_barCount == 2); // health + armor, no breath
    // Alt mode: clock/money only.
    w.m_bAltDrawingMode = true;
    g_barCount = 0;
    g_printCount = 0;
    w.Draw();
    CHECK(g_printCount == 2 && g_barCount == 0);
    w.m_bAltDrawingMode = false;
    // Menu closed: nothing but gamma + swipe arrows.
    MenuManagerStub[0x19] = 0;
    g_printCount = 0;
    w.Draw();
    CHECK(g_printCount == 0 && g_gammaLast == 0);
    MenuManagerStub[0x19] = 1;
    // Swipe arrow while touched and dragged left.
    CWidget::m_pInitialTouchWidget[0] = &w;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 0.0f);
    g_touchX = 50.0f;
    g_spriteDrawCount = 0;
    w.Draw();
    CHECK_F(w.m_fSwipeLeftTime, 0.66f);
    CHECK(g_spriteDrawCount >= 1);
    CWidget::m_pInitialTouchWidget[0] = nullptr;

    if (failures == 0)
        std::printf("test_widget_player_info: all checks passed\n");
    return failures ? 1 : 0;
}
