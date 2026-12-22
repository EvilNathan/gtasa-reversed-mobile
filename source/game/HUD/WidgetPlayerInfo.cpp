#include "WidgetPlayerInfo.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// CWidgetPlayerInfo, reversed from libGTASA.so arm64
// 0x37CCE0..0x37E784 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline. Field names for raw offsets are from the
// canonical headers of those classes (TERAMATI offsets); where a
// name is not established it is marked BELUM TERBUKTI.

namespace ext { // external symbols, original mangled names
void GammaSet(uint8 on) asm("_Z12emu_GammaSeth");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerWanted(int32 player) asm("_Z16FindPlayerWantedi");
int32 FindPlayerSlotWithPedPointer(void* ped)
    asm("_ZN6CWorld28FindPlayerSlotWithPedPointerEPv");
bool FrenzyOnGoing() asm("_ZN7CDarkel13FrenzyOnGoingEv");
bool IsPedShootable(void* ped) asm("_ZN4CPed14IsPedShootableEv");
int32 GetWeaponSkill(void* ped) asm("_ZN4CPed14GetWeaponSkillEv");
void* GetTaskJetPack(void const* intelligence)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* GetTaskSwim(void const* intelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* GetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
float GetStatValue(uint16 stat) asm("_ZN6CStats12GetStatValueEt");
float GetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
bool Use360ClassicVitalStatsHack()
    asm("_ZN4CHID27Use360ClassicVitalStatsHackEv");
bool HIDIsJustPressed(HIDMapping mapping)
    asm("_ZN4CHID13IsJustPressedE10HIDMapping");
int32 HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
void FontSetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
void FontSetDropShadowPosition(int8 pos)
    asm("_ZN5CFont21SetDropShadowPositionEa");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
void FontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void Sprite2dDraw(CSprite2d* self, CRect const& rect,
                  CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
void DrawBarChart(float x, float y, uint16 width, uint8 height,
                  float percentage, int8 progressAdd,
                  uint8 drawPercentage, uint8 drawBorder,
                  CRGBA colour1, CRGBA colour2)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
void HoldEffectDraw(void* self) asm("_ZN11CHoldEffect4DrawEv");
CRGBA HudColoursGetRGB(void* self, uint8 index, uint8 alpha)
    asm("_ZN11CHudColours6GetRGBEhh");
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* RwTextureRead(char const* name, char const* mask)
    asm("_Z13RwTextureReadPKcS0_");
void* TextureDatabaseGetDatabase(char const* name)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void TextureDatabaseRegister(void* db)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
void RenderOneXLUSprite(float x, float y, float z, float w,
                        float h, uint8 r, uint8 g, uint8 b,
                        int16 intensity, float rhw, uint8 alpha,
                        uint8 flipU, uint8 flipV, float u1,
                        float u2)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");

// Globals (addresses TERAMATI from GOT relocations).
extern uint8 Players[] asm("_ZN6CWorld7PlayersE"); // 0xBDC738
extern uint8 PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char HudColour[] asm("HudColour");          // 0xC20E91
extern char gString[] asm("gString");
extern uint16 gGxtString[] asm("gGxtString");
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager");
extern uint8 bDisplayHud asm("_ZN11CTheScripts11bDisplayHudE");
extern uint8 TheCamera[] asm("TheCamera");         // 0xBBA8D0
extern uint16 ItemToFlash asm("_ZN4CHud13m_ItemToFlashE");
extern uint32 TimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float AspectRatio asm("_ZN5CDraw15ms_fAspectRatioE");
extern uint8 GameClockHours asm("_ZN6CClock18ms_nGameClockHoursE");
extern uint8 GameClockMinutes
    asm("_ZN6CClock20ms_nGameClockMinutesE");
extern uint8 UsingEFIGSLanguage
    asm("_ZN5CFont18UsingEFIGSLanguageE");
extern void* ModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* RwEngineInstance asm("RwEngineInstance");
extern CSprite2d HudSprites[] asm("_ZN4CHud7SpritesE");
extern uint8 MobileSettingsSettings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
extern uint8 MobileMenu[] asm("gMobileMenu"); // 0x8BE780
extern uint8 UserPause asm("_ZN6CTimer11m_UserPauseE");
extern uint8 CodePause asm("_ZN6CTimer11m_CodePauseE");
extern uint8 TakePhoto asm("_ZN7CWeapon13ms_bTakePhotoE");
extern int32 CineyCamProcessedOnFrame
    asm("gbCineyCamProcessedOnFrame");
extern int32 FrameCounter asm("_ZN6CTimer14m_FrameCounterE");

struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

namespace {
// Raw field access at TERAMATI offsets of not-yet-integrated
// classes (CPed, CPlayerInfo, CWanted, ...).
template <typename T> T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T> T At(void const* base, int32 offset) {
    return *reinterpret_cast<T const*>(
        static_cast<uint8 const*>(base) + offset);
}

// CPlayerInfo stride 0x1D8 (TERAMATI).
uint8* PlayerInfo(int32 player) {
    return ext::Players + player * 0x1D8;
}
void* PlayerPed(int32 player) { return At<void*>(PlayerInfo(player), 0); }

// Flash blink shared by the three bars and DrawWanted: hidden
// while (time % 350) < 151 (TERAMATI magic modulo).
bool FlashOff() { return ext::TimeInMilliseconds % 350 < 151; }

float ScreenWidth(CWidgetPlayerInfo const* w) {
    return std::fabs(w->m_RectScreen.right - w->m_RectScreen.left);
}
float ScreenHeight(CWidgetPlayerInfo const* w) {
    return std::fabs(w->m_RectScreen.bottom - w->m_RectScreen.top);
}
// y of a bar/text row: top + fraction * |bottom - top|.
float RowY(CWidgetPlayerInfo const* w, float fraction) {
    return w->m_RectScreen.top +
           std::fabs(w->m_RectScreen.bottom - w->m_RectScreen.top) *
               fraction;
}
} // namespace

// 0x37CCE0. Flags 0x402, HID mapping vital-stats (14).
CWidgetPlayerInfo::CWidgetPlayerInfo(char const* textureName,
                                     WidgetPosition const& pos)
    : CWidget(textureName, pos, 0x402, HID_MAPPING_VITAL_STATS),
      m_LastWanted(0),
      m_LastBreathTime(0),
      m_fSwipeLeftTime(0.0f),
      m_fSwipeRightTime(0.0f),
      m_bAltDrawingMode(false) {
    // m_RectWeapon keeps the CRect default (TERAMATI qword load).
    SetTexture(m_SpriteSwipe, const_cast<char*>("SwipeArrow"), true);
    CreateHoldEffect("SquareTick", true, CRGBA(255, 255, 255, 255),
                     true);
    m_fHoldEffectPeriod = 0.5f;
}

// 0x37E708 (D2; D0/D1 compiler-generated, same body). The sprite
// member destructor and the base destructor do all the work.
CWidgetPlayerInfo::~CWidgetPlayerInfo() {}

// 0x37E778.
char const* CWidgetPlayerInfo::GetName() { return "PlayerInfo"; }

// 0x37CD98.
void CWidgetPlayerInfo::Update() {
    CWidget::Update();
    ManageAlpha();
    // Weapon rect: right portion of the screen rect; the fraction
    // depends on the aspect ratio (TERAMATI constants).
    float fraction = (double)ext::AspectRatio > 1.9 ? 0.35f : 0.4f;
    float width = ScreenWidth(this);
    m_RectWeapon.left =
        m_RectScreen.left + width * (1.0f - fraction);
    m_RectWeapon.top = m_RectScreen.top + fraction * width;
    m_RectWeapon.right = m_RectScreen.right;
    m_RectWeapon.bottom = m_RectScreen.top;
    if (m_pHoldEffect) {
        // Square hold-effect rect centred on the weapon rect,
        // half-side 0.52 * weapon width (TERAMATI).
        float half = std::fabs(m_RectWeapon.right -
                               m_RectWeapon.left) *
                     0.52f;
        float cx = (m_RectWeapon.left + m_RectWeapon.right) * 0.5f;
        float cy = (m_RectWeapon.top + m_RectWeapon.bottom) * 0.5f;
        m_pHoldEffect->m_RectScreen =
            CRect(cx - half, cy + half, cx + half, cy - half);
        if (m_fTapHoldTime >= 0.5f ||
            ext::Use360ClassicVitalStatsHack())
            m_pHoldEffect->m_fProgress = 0.0f;
    }
    // Alt drawing while the wager widget (180, TERAMATI) is on.
    CWidget* wager = CTouchInterface::m_pWidgets[180];
    m_bAltDrawingMode = wager && wager->GetEnabled();
}

// 0x37CE9C. Quirk: the padded flag is ignored; the test is
// against m_RectWeapon only, edges inclusive.
bool CWidgetPlayerInfo::CoordsAreInsideWidget(
    CVector2D const& coords, bool) {
    return coords.x >= m_RectWeapon.left &&
           coords.x <= m_RectWeapon.right &&
           coords.y >= m_RectWeapon.bottom &&
           coords.y <= m_RectWeapon.top;
}

// Shared bar geometry (inlined in all three bars, TERAMATI):
// width = trunc(min(frac,1) * screenWidth * 0.55), height =
// trunc(screenHeight * 0.095), y = trunc(param y). Health/armor
// are right-aligned to left + 0.55 * screenWidth; breath starts
// at trunc(screen left) instead (quirk).
namespace {
void DrawBar(CWidgetPlayerInfo const* w, float widthFrac, float y,
             float percentage, CRGBA colour, bool rightAlign) {
    int32 width = (int32)(std::fmin(widthFrac, 1.0f) *
                          ScreenWidth(w) * 0.55f);
    int32 height = (int32)(ScreenHeight(w) * 0.095f);
    float x = rightAlign
                  ? (float)(int32)(w->m_RectScreen.left +
                                   ScreenWidth(w) * 0.55f -
                                   (float)(uint32)width)
                  : (float)(int32)w->m_RectScreen.left;
    ext::DrawBarChart(x, (float)(int32)y, (uint16)width,
                      (uint8)height, percentage, 0, 0, 1, colour,
                      CRGBA(0, 0, 0, 0));
}
} // namespace

// 0x37D770. Flash item 4; low health (<= 9) flashes too.
void CWidgetPlayerInfo::RenderHealthBar(int32 player, float y) {
    if (ext::ItemToFlash == 4 && FlashOff())
        return;
    void* ped = PlayerPed(player);
    float health = At<float>(ped, 0x6AC); // CPed::m_nHealth
    if ((int32)health <= 9 && FlashOff())
        return;
    float widthFrac = ext::GetStatValue(24) / 1000.0f;
    uint8 maxHealth = At<uint8>(PlayerInfo(player), 0x18B);
    float percentage = health / (float)maxHealth * 100.0f;
    DrawBar(this, widthFrac, y, percentage,
            ext::HudColoursGetRGB(ext::HudColour, 0, m_Color.a),
            true);
}

// 0x37DAE4. Flash item 10. Breath is player-data m_fBreath
// (0x58) over the fat/muscle modifier for ability 8.
void CWidgetPlayerInfo::RenderBreathBar(int32 player, float y) {
    if (ext::ItemToFlash == 10 && FlashOff())
        return;
    void* playerData = At<void*>(PlayerPed(player), 0x540);
    float breath = At<float>(playerData, 0x58);
    float percentage =
        std::fmin(breath / ext::GetFatAndMuscleModifier(8), 1.0f) *
        100.0f;
    DrawBar(this, 1.0f, y, percentage,
            CRGBA(0x89, 0xA2, 0xC0, m_Color.a), false);
}

// 0x37D93C. Flash item 3. Quirk: while flashing, the bar draws
// even at armour <= 1; otherwise armour <= 1 hides it.
void CWidgetPlayerInfo::RenderArmorBar(int32 player, float y) {
    float armour = At<float>(PlayerPed(player), 0x6B4);
    if (ext::ItemToFlash == 3) {
        if (FlashOff())
            return;
    } else if (armour <= 1.0f) {
        return;
    }
    uint8 maxArmour = At<uint8>(PlayerInfo(player), 0x18C);
    float widthFrac = (float)maxArmour / 150.0f;
    float percentage =
        std::fmin(armour / (float)maxArmour, 1.0f) * 100.0f;
    DrawBar(this, widthFrac, y, percentage,
            ext::HudColoursGetRGB(ext::HudColour, 5, m_Color.a),
            true);
}

namespace {
// Current weapon slot of a ped (TERAMATI offsets): slots at
// CPed+0x730 stride 0x20, current index int8 at +0x8DC, type at
// slot+0x00, ammo in clip +0x08, ammo total +0x0C.
uint8* CurrentWeapon(void* ped) {
    int32 slot = At<int8>(ped, 0x8DC);
    return static_cast<uint8*>(ped) + 0x730 + slot * 0x20;
}
} // namespace

// 0x37DC3C.
void CWidgetPlayerInfo::DrawWeaponIcon(CPed* ped_, CRect rect,
                                       float alpha) {
    void* ped = ped_;
    ext::RwRenderStateSet(9, reinterpret_cast<void*>(2));
    int32 type = At<int32>(CurrentWeapon(ped), 0);
    void* info = ext::GetWeaponInfo(type, 1);
    int32 modelId = At<int32>(info, 0xC);
    if (modelId < 1) {
        // Fist/no model: first HUD sprite (TERAMATI).
        ext::Sprite2dDraw(&ext::HudSprites[0], rect,
                          CRGBA(255, 255, 255, (uint8)(int32)alpha));
        return;
    }
    ext::TextureDatabaseRegister(
        ext::TextureDatabaseGetDatabase("gta3"));
    char name[32];
    char iconName[64];
    // Model name at CBaseModelInfo+0xC (TERAMATI).
    std::strcpy(name,
                reinterpret_cast<char*>(ext::ModelInfoPtrs[modelId]) +
                    0xC);
    std::snprintf(iconName, sizeof(iconName), "%sicon", name);
    void* texture = ext::RwTextureRead(iconName, "");
    if (!texture) {
        // Retry after a RwEngineInstance callback at vtable-like
        // offset 0x228 (name BELUM TERBUKTI; likely a name
        // fix-up). Quirk: a second failure returns with render
        // state 9 still set and no state-8 reset.
        void** engine = static_cast<void**>(ext::RwEngineInstance);
        reinterpret_cast<void (*)(char*)>(engine[0x228 / 8])(name);
        std::snprintf(iconName, sizeof(iconName), "%sicon", name);
        texture = ext::RwTextureRead(iconName, "");
        if (!texture)
            return;
    }
    ext::RwRenderStateSet(6, nullptr);
    ext::RwRenderStateSet(1, At<void*>(texture, 0)); // raster
    float halfW = std::fabs(rect.right - rect.left) * 0.5f;
    float halfH = std::fabs(rect.top - rect.bottom) * 0.5f;
    // intensity 255, alpha in the byte after rhw (TERAMATI
    // disasm 0x37DD64: w3=255, w4=fcvtzs alpha; batch66
    // _av DrawHelpIcon logged orig 255 vs rev alpha).
    ext::RenderOneXLUSprite(rect.left + halfW, rect.bottom + halfH,
                            10.0f, halfW, halfH, 255, 255, 255,
                            255, 1.0f, (uint8)(int32)alpha, 0, 0,
                            0.0f, 0.0f);
    ext::RwRenderStateSet(8, nullptr);
}

// 0x37DE18.
void CWidgetPlayerInfo::DrawAmmo(CPed* ped_, CRect rect,
                                 float alpha) {
    void* ped = ped_;
    uint8* weapon = CurrentWeapon(ped);
    int32 total = At<int32>(weapon, 0xC);
    int32 clip = At<int32>(weapon, 0x8);
    // 9999+ reserve ammo hides the counter (TERAMATI).
    if (std::fmin((float)(total - clip), 9999.0f) == 9999.0f)
        return;
    if (ext::FrenzyOnGoing())
        return;
    int32 type = At<int32>(weapon, 0);
    // Weapon types with no ammo display (TERAMATI bitmask).
    static const uint64 kHiddenTypes = 0x41000000FC01ULL;
    if ((uint32)type <= 0x2E && (kHiddenTypes >> type) & 1)
        return;
    // CWeaponInfo fields +0x00 / +0x14 / +0x20 (names BELUM
    // TERBUKTI; +0x20 is the clip size, TERAMATI from use).
    if (At<int32>(ext::GetWeaponInfo(type, 1), 0) == 5)
        return;
    if (At<int32>(ext::GetWeaponInfo(type, 1), 0x14) < 2)
        return;
    void* info =
        ext::GetWeaponInfo(type, (int8)ext::GetWeaponSkill(ped));
    uint16 clipSize = At<uint16>(info, 0x20);
    if ((uint32)(clipSize - 2) <= 0x3E5) {
        int32 reserve = total - clip;
        if (type == 0x25) { // counts in tens (TERAMATI)
            reserve /= 10;
            clip /= 10;
        }
        std::sprintf(ext::gString, "%d-%d", reserve, clip);
    } else {
        std::sprintf(ext::gString, "%d", total);
    }
    ext::AsciiToGxtChar(ext::gString, ext::gGxtString);
    CFont::SetBackground(0, 0);
    CFont::SetOrientation(0);
    // Quirk: /640*640, i.e. just maximumWidth as a float.
    CFont::SetCentreSize((float)ext::RsGlobal.maximumWidth / 640.0f *
                         640.0f);
    CFont::SetProportional(1);
    CFont::SetFontStyle(ext::UsingEFIGSLanguage ? 1 : 6);
    CFont::SetEdge(1);
    CFont::SetColor(ext::HudColoursGetRGB(ext::HudColour, 3,
                                          (uint8)(int32)alpha));
    CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)(int32)alpha));
    // Scale from the widget screen rect, not the param rect
    // (TERAMATI); shrink to fit 0.425 * screen width.
    float scale = (float)((double)ScreenWidth(this) * 0.0055);
    CFont::SetScale(scale);
    float stringWidth =
        ext::FontGetStringWidth(ext::gGxtString, 1, 0);
    float maxWidth = ScreenWidth(this) * 0.425f;
    if (stringWidth > maxWidth)
        CFont::SetScale(maxWidth / stringWidth * scale);
    float x = (float)((double)rect.left +
                      (double)std::fabs(rect.right - rect.left) *
                          0.5);
    float y = rect.bottom +
              std::fabs(rect.top - rect.bottom) * 0.9f;
    CFont::PrintString(x, y, ext::gGxtString);
}

// 0x37E118. Six star slots; CWanted fields +0x2C level, +0x30
// level before parole, +0x0C last level-change time (TERAMATI).
void CWidgetPlayerInfo::DrawWanted() {
    void* wanted = ext::FindPlayerWanted(-1);
    int32 level = At<int32>(wanted, 0x2C);
    int32 levelBeforeParole =
        At<int32>(ext::FindPlayerWanted(-1), 0x30);
    bool unchanged = m_LastWanted == level;
    if (!unchanged)
        m_LastWanted = level;
    // Quirk: the first frame after a level change draws nothing
    // unless a parole level is pending.
    if (levelBeforeParole <= 0 && !(level > 0 && unchanged))
        return;
    CFont::SetBackground(0, 0);
    CFont::SetOrientation(2);
    CFont::SetProportional(1);
    CFont::SetFontStyle(ext::UsingEFIGSLanguage ? 0 : 4);
    uint16 star[32];
    ext::AsciiToGxtChar("]", star);
    float x = m_RectScreen.right;
    float y = m_RectScreen.top - ext::FontGetHeight(false);
    if ((double)ext::AspectRatio > 1.9)
        y -= 30.0f;
    float width = ScreenWidth(this);
    for (int32 i = 0; i < 6; i++) {
        CFont::SetEdge(1);
        CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.a));
        CFont::SetScale((float)((double)width * 0.007));
        bool print = false;
        if (i < level &&
            (ext::TimeInMilliseconds >
                 At<uint32>(ext::FindPlayerWanted(-1), 0xC) + 2000 ||
             !FlashOff())) {
            CFont::SetColor(
                ext::HudColoursGetRGB(ext::HudColour, 7, m_Color.a));
            print = true;
        } else if (i < levelBeforeParole && !FlashOff()) {
            // Dimmed HudColour entry at +0x1C..0x1E (TERAMATI),
            // scaled by 0.8 per channel.
            CFont::SetColor(CRGBA(
                (uint8)(int32)((float)(uint8)ext::HudColour[0x1C] * 0.8f),
                (uint8)(int32)((float)(uint8)ext::HudColour[0x1D] * 0.8f),
                (uint8)(int32)((float)(uint8)ext::HudColour[0x1E] * 0.8f),
                m_Color.a));
            print = true;
        } else if (i >= level) {
            CFont::SetEdge(0);
            CFont::SetColor(CRGBA(
                0, 0, 0,
                (uint8)(int32)((float)m_Color.a * 0.7f)));
            CFont::SetScale((float)((double)width * 0.0075));
            print = true;
        }
        // i < level but flashing off: slot skipped (TERAMATI).
        if (print) {
            CFont::PrintString(x, y, star);
            ext::FontRenderFontBuffer();
        }
        x += width * -0.15f;
    }
    CFont::SetEdge(0);
}

// 0x37E458.
bool CWidgetPlayerInfo::PassesDisplayConditions() {
    // DebugCam setting (settings[22].value, TERAMATI) while
    // paused: show only after 5 frames.
    if (At<int32>(ext::MobileSettingsSettings, 0x380) &&
        (ext::UserPause | ext::CodePause))
        return m_nFrameCount > 5;
    if (At<void*>(ext::MobileMenu, 0x30)) // pendingScreen
        return false;
    if (!ext::FrontEndMenuManager[0x19]) // name BELUM TERBUKTI
        return false;
    if (!ext::bDisplayHud)
        return false;
    if (ext::TakePhoto)
        return false;
    if (At<int32>(ext::MobileMenu, 0x24)) // screen stack count
        return false;
    if (ext::CineyCamProcessedOnFrame == ext::FrameCounter)
        return false;
    return ext::TheCamera[0x43] == 0; // m_WideScreenOn
}

// 0x37E528. Quirk: CHID::Implements(14) is called and its result
// ignored.
bool CWidgetPlayerInfo::IsHeldDown() {
    CHID::Implements(HID_MAPPING_VITAL_STATS);
    return m_fTapHoldTime >= m_fHoldEffectPeriod;
}

// 0x37E55C. Mapping 16 = next weapon.
bool CWidgetPlayerInfo::IsSwipedLeft() {
    if (CHID::Replaces(HID_MAPPING_NEXT_WEAPON))
        return ext::HIDIsJustPressed(HID_MAPPING_NEXT_WEAPON);
    if (CHID::Implements(HID_MAPPING_NEXT_WEAPON) &&
        ext::HIDIsJustPressed(HID_MAPPING_NEXT_WEAPON))
        return true;
    return CWidget::IsSwipedLeft();
}

// 0x37E5C0. Mapping 15 = prev weapon. Quirk: a release also
// counts as swipe-right when the input type is 0.
bool CWidgetPlayerInfo::IsSwipedRight() {
    if (CHID::Replaces(HID_MAPPING_PREV_WEAPON))
        return ext::HIDIsJustPressed(HID_MAPPING_PREV_WEAPON);
    if (CHID::Implements(HID_MAPPING_PREV_WEAPON) &&
        ext::HIDIsJustPressed(HID_MAPPING_PREV_WEAPON))
        return true;
    if (ext::HIDGetInputType() == 0 && IsReleased(nullptr))
        return true;
    return CWidget::IsSwipedRight();
}

// 0x37E644. Without HID, draws the weapon icon in a square at
// (x, y) of side z, with type as the alpha (quirk, TERAMATI).
void CWidgetPlayerInfo::DrawHelpIcon(char const* name, float x,
                                     float y, float z, int32 type) {
    if (CHID::Implements(m_HIDMapping)) {
        CHID::DrawHelpIcon(name, m_HIDMapping, x, y, z, type,
                           false);
        return;
    }
    void* ped = ext::FindPlayerPed(-1);
    if (ped)
        DrawWeaponIcon(static_cast<CPed*>(ped),
                       CRect(x, y + z, x + z, y), (float)type);
}

namespace {
// Swipe-arrow colour decision (inlined in Draw, TERAMATI): red
// unless the player can change weapon in a camera mode outside
// the set below. Field names from Ped.h/PlayerInfo.h/Camera.h.
bool SwipeArrowsRed() {
    void* ped = ext::FindPlayerPed(-1);
    if (!ped)
        return true;
    bool hasWeapon = false;
    for (int32 i = 0; i < 13; i++)
        if (At<int32>(ped, 0x730 + i * 0x20))
            hasWeapon = true;
    if (!hasWeapon)
        return true;
    if (!ext::IsPedShootable(ped))
        return true;
    if (At<int32>(ped, 0x54C) == 36) // m_nPedState
        return true;
    int32 slot = ext::FindPlayerSlotWithPedPointer(ped);
    if (At<void*>(PlayerInfo(slot), 0xE0)) // pRemoteVehicle
        return true;
    if (ext::FrenzyOnGoing())
        return true;
    if (At<void*>(ped, 0x150)) // m_pAttachToEntity
        return true;
    if (ext::GetTaskJetPack(At<void*>(ped, 0x538)))
        return true;
    if (At<void*>(ped, 0x8E0)) // m_pEntLockOnTarget
        return true;
    void* playerData = At<void*>(ped, 0x540);
    uint32 flags = At<uint32>(playerData, 0x48);
    if (flags & (1u << 3)) // m_bFreeAiming
        return true;
    if (flags & (1u << 11)) // m_bInVehicleDontAllowWeaponChange
        return true;
    if (At<uint8>(playerData, 0xA1)) // m_bDontAllowWeaponChange
        return true;
    uint32 mode = At<uint16>(ext::TheCamera, 0x80C);
    // PlayerWeaponMode values that keep the arrows red.
    static const uint64 kRedModes = 0x308B08000003ULL; // mode-7
    if (mode - 7 > 45)
        return false;
    return (kRedModes >> (mode - 7)) & 1;
}

void DrawSwipeArrow(CWidgetPlayerInfo* w, float time, bool left,
                    bool red) {
    if (time <= 0.0f)
        return;
    float weaponWidth =
        std::fabs(w->m_RectWeapon.right - w->m_RectWeapon.left);
    float pad = std::fabs(w->m_RectWeapon.top -
                          w->m_RectWeapon.bottom) *
                0.1f;
    CRect rect;
    rect.top = w->m_RectWeapon.top - pad;
    rect.bottom = w->m_RectWeapon.bottom + pad;
    if (left) {
        rect.left = w->m_RectWeapon.left - weaponWidth * 0.2f;
        rect.right = w->m_RectWeapon.left;
    } else {
        rect.left = w->m_RectWeapon.right;
        rect.right = w->m_RectWeapon.right + weaponWidth * 0.2f;
    }
    uint8 alpha = (uint8)(int32)(time * (float)w->m_Color.a);
    CRGBA colour = red ? CRGBA(255, 0, 0, alpha)
                       : CRGBA(255, 255, 255, alpha);
    ext::Sprite2dDraw(&w->m_SpriteSwipe, rect, colour);
}
} // namespace

// 0x37CEFC.
void CWidgetPlayerInfo::Draw() {
    ext::GammaSet(1);
    if (CWidget::m_pInitialTouchWidget[m_nTouchIndex] == this) {
        CVector2D pos =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        float anchorX = CWidget::m_vecTouchAnchor[m_nTouchIndex].x;
        if (pos.x < anchorX - CWidget::SWIPE_DISTANCE)
            m_fSwipeLeftTime = 0.66f;
        pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
        if (pos.x > anchorX + CWidget::SWIPE_DISTANCE)
            m_fSwipeRightTime = 0.66f;
    }
    m_fSwipeLeftTime = std::fmax(
        (float)((double)m_fSwipeLeftTime - CWidget::m_fElapsedTime),
        0.0f);
    bool red = SwipeArrowsRed();
    DrawSwipeArrow(this, m_fSwipeLeftTime, true, red);
    float rightTime =
        (float)((double)m_fSwipeRightTime - CWidget::m_fElapsedTime);
    m_fSwipeRightTime = rightTime > 0.0f ? rightTime : 0.0f;
    DrawSwipeArrow(this, m_fSwipeRightTime, false, red);

    if (!ext::FrontEndMenuManager[0x19] || !ext::bDisplayHud) {
        ext::GammaSet(0);
        return;
    }
    int32 player = ext::PlayerInFocus;
    void* ped = PlayerPed(player);
    float width = ScreenWidth(this);
    float textX = m_bAltDrawingMode
                      ? m_RectScreen.right
                      : m_RectScreen.left + width * 0.55f;

    // Clock.
    CFont::SetBackground(0, 0);
    CFont::SetProportional(0);
    CFont::SetFontStyle(ext::UsingEFIGSLanguage ? 3 : 5);
    CFont::SetOrientation(2);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(1);
    CFont::SetScale((float)((double)width * 0.006));
    CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.a));
    CFont::SetColor(
        ext::HudColoursGetRGB(ext::HudColour, 5, m_Color.a));
    std::sprintf(ext::gString, "%02d:%02d", ext::GameClockHours,
                 ext::GameClockMinutes);
    ext::AsciiToGxtChar(ext::gString, ext::gGxtString);
    CFont::PrintString(textX, RowY(this, 0.05f), ext::gGxtString);

    // Money (DisplayScore).
    CFont::SetProportional(0);
    CFont::SetBackground(0, 0);
    CFont::SetOrientation(2);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetFontStyle(ext::UsingEFIGSLanguage ? 3 : 5);
    ext::FontSetDropShadowPosition(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.a));
    CFont::SetEdge(1);
    CFont::SetScale(width * 0.00525f);
    int32 money = At<int32>(PlayerInfo(player), 0xF4);
    CFont::SetColor(ext::HudColoursGetRGB(
        ext::HudColour, money < 0 ? 0 : 1, m_Color.a));
    std::sprintf(ext::gString, "$%d", money);
    ext::AsciiToGxtChar(ext::gString, ext::gGxtString);
    if (money >= 10000000)
        CFont::SetScale(width * 0.00485f);
    CFont::PrintString(textX, RowY(this, 0.255f), ext::gGxtString);

    if (m_bAltDrawingMode) {
        ext::GammaSet(0);
        return;
    }
    RenderHealthBar(player, RowY(this, 0.455f));
    RenderArmorBar(player, RowY(this, 0.565f));
    void* ped2 = PlayerPed(1);
    if (ped2) {
        RenderHealthBar(1, RowY(this, 1.455f));
        RenderArmorBar(1, RowY(this, 1.565f));
    }
    // Breath bar while swimming, in a boat (vehicle flags
    // +0x65 bit 0 and +0x56B bit 6, names BELUM TERBUKTI), or
    // for 500 ms after the breath ran below the modifier.
    void* intelligence = At<void*>(ped, 0x538);
    bool showBreath = ext::GetTaskSwim(intelligence) != nullptr;
    if (!showBreath && (At<uint8>(ped, 0x585) & 1)) {
        void* vehicle = At<void*>(ped, 0x708); // m_pMyVehicle
        if (vehicle && (At<uint8>(vehicle, 0x65) & 1) &&
            (At<uint8>(vehicle, 0x56B) & 0x40))
            showBreath = true;
    }
    if (!showBreath) {
        void* playerData = At<void*>(ped, 0x540);
        if (At<float>(playerData, 0x58) <
                ext::GetFatAndMuscleModifier(8) &&
            m_LastBreathTime + 500 > ext::TimeInMilliseconds)
            showBreath = true;
    }
    if (showBreath) {
        RenderBreathBar(player, RowY(this, 0.675f));
        m_LastBreathTime = ext::TimeInMilliseconds;
    }
    float alpha = (float)m_Color.a;
    DrawWeaponIcon(static_cast<CPed*>(ped), m_RectWeapon, alpha);
    float height = ScreenHeight(this);
    if (ped2) {
        CRect shifted = m_RectWeapon;
        shifted.top += height;
        shifted.bottom += height;
        DrawWeaponIcon(static_cast<CPed*>(ped2), shifted, alpha);
    }
    if (m_pHoldEffect)
        ext::HoldEffectDraw(m_pHoldEffect);
    DrawAmmo(static_cast<CPed*>(ped), m_RectWeapon, alpha);
    if (ped2) {
        CRect shifted = m_RectWeapon;
        shifted.top += height;
        shifted.bottom += height;
        DrawAmmo(static_cast<CPed*>(ped2), shifted, alpha);
    }
    DrawWanted();
    ext::GammaSet(0);
}
