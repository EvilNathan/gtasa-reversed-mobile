// StatsScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 3815). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor does not initialise lastCoords; Update's drag
//   branch reads lastCoords.y before the first Update writes
//   it, so a first-frame drag uses indeterminate memory.
// - Update auto-scrolls at +20/s whenever neither LOOK_Y
//   direction is pressed and the pointer is not dragging;
//   scrollPos is only clamped below (-200), never above.
// - Render wraps each line's y by the total list height into
//   [50, maximumHeight + 20], then culls y <= 20 or y >= 450
//   without resetting the y-state used by the alpha fade, so
//   a culled line can leak its y + 8.5 into the next drawn
//   line's alpha for y in (20, 50].
// - The top alpha fade (y + 20) * 8 for 50 < y < 80 is always
//   clamped to 255; only the bottom fade (420 - y) * 8 bites.
// - The wide-value tag list checks "NOSTUC" twice (first and
//   last); a wide value line advances the list by 17 and does
//   not clear the suppress-value flag, unlike a normal value.
// - Line 1 of a 16-line list suppresses its value unless the
//   category is 2, and ANDs the suppress flag with that test.
// - The criminal-rating number is drawn at x = ratingY + 10
//   (the same variable as its y), not next to the label.
// - ConstructStatLine is called again for a label line and
//   once more for line + 1 to build the combined string.
#include "StatsScreen.h"

#include <cmath>
#include <cstdio>

namespace {

// MenuScreen methods not declared in MobileMenu.h's minimal
// MenuScreen; TextAlign is passed as its int value (0 or 2).
extern "C" {
CVector2D MenuScreenDrawTextDirect(void* screen, uint16* text,
                                   int32 align, int32 font,
                                   CRGBA* colour, bool shadow,
                                   CVector2D pos, CVector2D size,
                                   bool wrap, int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi"); // 0x3552F8
void MenuScreenDrawSlider(void* screen, CVector2D pos,
                          CVector2D end, float frac, bool drawNub,
                          uint8 alpha, bool unused)
    asm("_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb");
    // 0x3555DC
void AddMenuStat(int32 stat, int32 value)
    asm("_Z11AddMenuStat8MenuStati"); // 0x36BC08
bool CHIDIsPressedPositive(int32 mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping"); // 0x3469C0
bool CHIDIsPressedNegative(int32 mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping"); // 0x346A0C
int32 CStatsConstructStatLine(int32 line, uint8 category)
    asm("_ZN6CStats17ConstructStatLineEih"); // 0x4FBFD0
float CStatsGetStatValue(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt"); // 0x4FADBC
uint16* CStatsFindCriminalRatingString()
    asm("_ZN6CStats24FindCriminalRatingStringEv"); // 0x4FB8E8
int32 CStatsFindCriminalRatingNumber()
    asm("_ZN6CStats24FindCriminalRatingNumberEv"); // 0x4FBE34
uint16* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C
uint8 CMessagesGxtStringCompare(uint16* a, uint16* b, uint16 len)
    asm("_ZN9CMessages16GxtStringCompareEPtS0_t"); // 0x66B1D4
float CFontGetStringWidth(uint16* str, uint8 wholeString,
                          uint8 introText)
    asm("_ZN5CFont14GetStringWidthEPthh"); // 0x6CE760
float CFontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb"); // 0x6CCE5C
void CFontSetScale(float scale)
    asm("_ZN5CFont8SetScaleEf"); // 0x6CEFBC
void GxtCharStrcpy(uint16* dst, const uint16* src)
    asm("_Z13GxtCharStrcpyPtPKt"); // 0x6CBF58
void GxtCharStrcat(uint16* dst, uint16* src)
    asm("_Z13GxtCharStrcatPtS_"); // 0x6CBF18
void AsciiToGxtChar(const char* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt"); // 0x6CBEF0
void* FindPlayerPed(int32 player)
    asm("_Z13FindPlayerPedi"); // 0x4EFAE0
int8 CPedGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv"); // 0x597464
} // extern "C"

} // namespace

struct RsGlobalType {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};

extern RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320
extern int32 lastDevice asm("lastDevice");    // 0x8BE850
extern uint8 TheText[] asm("TheText");        // 0xCA0888
extern uint16 gGxtString[] asm("gGxtString");   // 0xCA1338
extern uint16 gGxtString2[] asm("gGxtString2"); // 0xCA1784
extern char gString[] asm("gString");           // 0xBC0CE8
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager");
    // 0xC1DE40; byte at +0x48 compared to 5 (name BELUM TERBUKTI)
extern uint16 CStats_m_ThisStatIsABarChart
    asm("_ZN6CStats21m_ThisStatIsABarChartE"); // 0xBD5E0C

namespace {
// HID_MAPPING_LOOK_Y (HID.h, TERAMATI).
constexpr int32 kLookY = 29;

bool MatchesAnyTag(const char* const* tags, uint32 count,
                   uint16* text) {
    for (uint32 i = 0; i < count; i++) {
        if (CMessagesGxtStringCompare(CTextGet(TheText, tags[i]),
                                      text, 0x190) != 0)
            return true;
    }
    return false;
}
} // namespace

// 0x364A80
StatsScreen::StatsScreen()
    : SelectScreen("FEH_STA", true), scrollPos(-200.0f),
      currentCategory(0) {
    // lastCoords deliberately uninitialised (see quirk note).
    AddMenuStat(3, 1);
    AddMenuStat(currentCategory + 14, 1);
    AddItem(new ActionSelection("FES_PLA", &StatsCat, 0));
    AddItem(new ActionSelection("FES_MON", &StatsCat, 1));
    AddItem(new ActionSelection("FES_WEA", &StatsCat, 2));
    AddItem(new ActionSelection("FES_CRI", &StatsCat, 3));
    AddItem(new ActionSelection("FES_GAN", &StatsCat, 4));
    AddItem(new ActionSelection("FES_ACH", &StatsCat, 5));
    AddItem(new ActionSelection("FES_MIS", &StatsCat, 6));
    AddItem(new ActionSelection("FES_MSC", &StatsCat, 7));
}

// 0x364CB4 — static; screen is the StatsScreen itself.
void StatsScreen::StatsCat(SelectScreen* screen, int32 data) {
    StatsScreen* self = static_cast<StatsScreen*>(screen);
    if (self->currentCategory == data)
        return;
    self->scrollPos = -200.0f;
    self->currentCategory = data;
    AddMenuStat(data + 14, 1);
}

// 0x364D04
void StatsScreen::Update(float dt) {
    SelectScreen::Update(dt);
    if (CHIDIsPressedPositive(kLookY)) {
        scrollPos += dt * 150.0f;
    } else if (CHIDIsPressedNegative(kLookY)) {
        scrollPos += dt * -150.0f;
    } else if (gMobileMenu.pointerMode &&
               gMobileMenu.pointerState[lastDevice] == 3 &&
               gMobileMenu.pointerCoords[lastDevice].x > 200.0f) {
        scrollPos = std::fmax(scrollPos, -30.0f);
        scrollPos -= gMobileMenu.pointerCoords[lastDevice].y -
                     lastCoords.y;
    } else {
        scrollPos += dt * 20.0f;
    }
    if (scrollPos < -200.0f)
        scrollPos = -200.0f;
    lastCoords = gMobileMenu.pointerCoords[lastDevice];
}

// 0x365780
float StatsScreen::GetMenuRight() { return 200.0f; }

// 0x364E30 — argument forwarded to SelectScreen::Render.
void StatsScreen::Render(int arg) {
    int32 numLines =
        CStatsConstructStatLine(99999, static_cast<uint8>(
                                           currentCategory));
    CRGBA grey(240, 240, 240, 255);
    CRGBA white(255, 255, 255, 255);

    if (numLines >= 1) {
        float totalHeight = static_cast<float>(numLines + 7) * 34.0f;
        float yBase = 16.0f - std::fmax(scrollPos, -30.0f);
        float posY = 0.0f; // y-state leaked across culled lines
        bool suppressValue = false;
        int32 i = 0;
        do {
            CStatsConstructStatLine(
                i, static_cast<uint8>(currentCategory));
            if (gGxtString[0] != 0)
                yBase += 34.0f;
            float y = yBase;
            while (y < 50.0f)
                y += totalHeight;
            while (y > static_cast<float>(RsGlobal.maximumHeight) +
                           20.0f)
                y -= totalHeight;
            if (y <= 20.0f || y >= 450.0f) {
                i++; // culled: posY/suppressValue retained
                continue;
            }

            float alphaF;
            if (y > 390.0f && y < 420.0f)
                alphaF = (420.0f - y) * 8.0f;
            else
                alphaF = posY;
            if (y > 50.0f && y < 80.0f)
                alphaF = (y + 20.0f) * 8.0f;
            if (y >= 80.0f && y <= 390.0f)
                alphaF = 255.0f;
            uint8 alpha = static_cast<uint8>(
                static_cast<int32>(std::fmin(alphaF, 255.0f)));
            grey.a = alpha;
            white.a = alpha;

            posY = y + 8.5f;
            CRGBA colour = grey;
            MenuScreenDrawTextDirect(
                this, gGxtString, 0, 1, &colour, true,
                CVector2D(210.0f, posY),
                CVector2D(currentCategory == 0 ? 210.0f : 240.0f,
                          17.0f),
                false, nullptr);

            if (CStats_m_ThisStatIsABarChart != 0) {
                float frac = CStatsGetStatValue(
                                 CStats_m_ThisStatIsABarChart) /
                             1000.0f;
                frac = std::fmin(frac, 1.0f);
                if (frac < 0.0f)
                    frac = 0.0f;
                MenuScreenDrawSlider(this, CVector2D(460.0f, posY),
                                     CVector2D(610.0f, y + 25.5f),
                                     frac, false, alpha, false);
            } else {
                // "NOSTUC" is checked twice in the original.
                static const char* const kWideTags[] = {
                    "NOSTUC", "INSTUN", "PRINST", "DBINST", "DBPINS",
                    "TRINST", "PRTRST", "QUINST", "PQUINS", "NOSTUC",
                };
                static const char* const kLabelTags[] = {
                    "STAT328", "ST_LAB0", "ST_LAB1", "ST_LAB2",
                };
                if (MatchesAnyTag(kLabelTags, 4, gGxtString)) {
                    // Label line: rebuild combined string.
                    CStatsConstructStatLine(
                        i, static_cast<uint8>(currentCategory));
                    uint16 space[2];
                    uint16 combined[256];
                    if (CMessagesGxtStringCompare(
                            CTextGet(TheText, "STAT328"), gGxtString,
                            0x190) == 0) {
                        GxtCharStrcpy(combined, gGxtString2);
                    } else {
                        int8 skill =
                            CPedGetWeaponSkill(FindPlayerPed(-1));
                        const char* tag = "WS_POOR";
                        if (skill == 2)
                            tag = "WS_PRO";
                        else if (skill == 1)
                            tag = "WS_STD";
                        GxtCharStrcpy(combined,
                                      CTextGet(TheText, tag));
                    }
                    AsciiToGxtChar(" ", space);
                    GxtCharStrcat(combined, space);
                    CStatsConstructStatLine(
                        i + 1, static_cast<uint8>(currentCategory));
                    GxtCharStrcat(combined, gGxtString2);
                    CRGBA valueColour = white;
                    if (FrontEndMenuManager[0x48] == 5) {
                        MenuScreenDrawTextDirect(
                            this, combined, 2, 1, &valueColour, true,
                            CVector2D(360.0f, posY),
                            CVector2D(250.0f, 17.0f), false, nullptr);
                    } else {
                        MenuScreenDrawTextDirect(
                            this, combined, 2, 1, &valueColour, true,
                            CVector2D(460.0f, posY),
                            CVector2D(150.0f, 17.0f), false, nullptr);
                    }
                    suppressValue = true;
                } else if (CFontGetStringWidth(gGxtString2, 1, 0) >
                               200.0f &&
                           MatchesAnyTag(kWideTags, 10,
                                         gGxtString2)) {
                    CRGBA valueColour = white;
                    MenuScreenDrawTextDirect(
                        this, gGxtString2, 2, 1, &valueColour, true,
                        CVector2D(330.0f, posY + 17.0f),
                        CVector2D(280.0f, 17.0f), false, nullptr);
                    yBase += 17.0f;
                } else if (numLines == 16 && i == 1) {
                    bool isCategory2 = currentCategory == 2;
                    if (suppressValue || isCategory2) {
                        suppressValue = suppressValue && isCategory2;
                    } else {
                        CRGBA valueColour = white;
                        MenuScreenDrawTextDirect(
                            this, gGxtString2, 2, 1, &valueColour,
                            true, CVector2D(460.0f, posY),
                            CVector2D(150.0f, 17.0f), false, nullptr);
                        suppressValue = false;
                    }
                } else if (suppressValue) {
                    suppressValue = false;
                } else {
                    CRGBA valueColour = white;
                    MenuScreenDrawTextDirect(
                        this, gGxtString2, 2, 1, &valueColour, true,
                        CVector2D(460.0f, posY),
                        CVector2D(150.0f, 17.0f), false, nullptr);
                    suppressValue = false;
                }
            }
            posY = 0.0f;
            i++;
        } while (i != numLines);
    }

    // Criminal rating footer (always drawn).
    std::sprintf(gString, "%d", CStatsFindCriminalRatingNumber());
    uint16 ratingNumber[256];
    AsciiToGxtChar(gString, ratingNumber);
    GxtCharStrcpy(gGxtString, CStatsFindCriminalRatingString());

    float height = static_cast<float>(RsGlobal.maximumHeight);
    CFontSetScale(height * 1.35f / 480.0f);
    float ratingY = height + height * -0.0f;
    float fontHeight = CFontGetHeight(false);
    if ((ratingY - fontHeight) * 480.0f / height <= 449.5f) {
        CFontSetScale(height * 1.35f / 480.0f);
        fontHeight = CFontGetHeight(false);
        ratingY = (height - fontHeight) * 480.0f / height;
    }

    CRGBA greyFooter(240, 240, 240, 255);
    float left = GetMenuLeft();
    MenuScreenDrawTextDirect(this, gGxtString, 0, 3, &greyFooter,
                             true, CVector2D(left, ratingY),
                             CVector2D(200.0f, 18.0f), false,
                             nullptr);
    CRGBA whiteFooter(255, 255, 255, 255);
    MenuScreenDrawTextDirect(this, ratingNumber, 0, 3, &whiteFooter,
                             true,
                             CVector2D(ratingY + 10.0f, ratingY),
                             CVector2D(200.0f, 18.0f), false,
                             nullptr);

    SelectScreen::Render(arg);
}
