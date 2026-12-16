// BriefScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 3682). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor does not initialise lastCoords, so a pointer drag
//   on the very first Update uses whatever was in memory.
// - ComputeTotalHeight/Render call GetMenuLeft() twice per
//   brief and use 630 - GetMenuLeft() as the text width (the
//   right edge is fixed, GetMenuRight is never called), and
//   ComputeTotalHeight draws with colour alpha 0.
// - Briefs are walked newest-first (PreviousBriefs[numBriefs-1]
//   down to [0]), skipping entries whose pMessage is null.
// - Update clamps fBriefDisplay to at most 100 but at least
//   150 - ComputeTotalHeight(); when the total height is under
//   50 the lower bound wins and the result exceeds 100. The
//   unclamped value is stored before ComputeTotalHeight runs.
// - With no scroll input the briefs auto-scroll downwards at
//   dt * 0.15 * 70; a pointer drag only counts while
//   pointerMode is on, pointerState[lastDevice] == 3 and the
//   pointer x is past 200, and then moves by the pointer y
//   delta since the previous Update.
// - DrawBack ignores its argument and always forwards false
//   to MenuScreen::DrawBack.
#include "BriefScreen.h"
#include "Messages.h" // CMessages::PreviousBriefs, Insert*InString

#include <cmath>

// ---- external types/functions (minimal, asm-labelled) ----
struct RsGlobalType {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};

namespace {

// HIDMapping values (DWARF HID.h, TERAMATI); HID.h itself
// cannot be included next to SelectScreen.h (duplicate
// CVector2D via Core/Range.h), same as SelectScreen.cpp.
constexpr int32 kHidLookY = 29;     // HID_MAPPING_LOOK_Y
constexpr int32 kHidPedMoveY = 31;  // HID_MAPPING_PED_MOVE_Y
constexpr int32 kHidMenuDown = 60;  // HID_MAPPING_MENU_DOWN
constexpr int32 kHidMenuUp = 61;    // HID_MAPPING_MENU_UP

extern "C" {
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool CHIDIsPressedPositive(int32 mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
bool CHIDIsPressedNegative(int32 mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
float CFontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
// MenuScreen::DrawTextDirect is not declared on the minimal
// MenuScreen in MobileMenu.h; the TextAlign argument is
// passed as its int value (0 = TA_Left). The CVector2D return
// (canonical MenuScreen.h) is ignored by both callers here.
CVector2D MenuScreenDrawTextDirect(void* screen, uint16* text,
                                   int32 align, int32 font,
                                   CRGBA* colour, bool shadow,
                                   CVector2D pos, CVector2D size,
                                   bool wrap, int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
} // extern "C"

} // namespace

extern uint16 gGxtString[] asm("gGxtString"); // 0xCA1338
extern RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320
extern int32 lastDevice asm("lastDevice");    // 0x8BE850

// 0x36578C
BriefScreen::BriefScreen() : CharSelectScreen("FEH_BRI", true) {
    numBriefs = 20;
    for (int32 i = 0; i < 20; i++) {
        if (!CMessages::PreviousBriefs[i].pMessage) {
            numBriefs = i;
            break;
        }
    }
    fBriefDisplay = 200.0f - ComputeTotalHeight();
}

// 0x365930
float BriefScreen::ComputeTotalHeight() {
    float total = 0.0f;
    for (int32 i = numBriefs; i > 0; i--) {
        CPreviousMessage& brief = CMessages::PreviousBriefs[i - 1];
        if (!brief.pMessage)
            continue;
        CMessages::InsertNumberInString(
            brief.pMessage, brief.NumberToInsert,
            brief.NumberToInsert2, brief.NumberToInsert3,
            brief.NumberToInsert4, brief.NumberToInsert5,
            brief.NumberToInsert6, gGxtString);
        CMessages::InsertStringInString(gGxtString,
                                        brief.pShortMessage);
        CRGBA colour(255, 255, 255, 0);
        int32 numLines = 0;
        float left = GetMenuLeft();
        float leftAgain = GetMenuLeft();
        MenuScreenDrawTextDirect(this, gGxtString, 0, 1, &colour,
                                 true, CVector2D(left, total),
                                 CVector2D(630.0f - leftAgain, 20.0f),
                                 true, &numLines);
        total += CFontGetHeight(false) *
                 (static_cast<float>(numLines) + 1.5f) /
                 (static_cast<float>(RsGlobal.maximumHeight) /
                  448.0f);
    }
    return total;
}

// 0x365AD8
void BriefScreen::Update(float dt) {
    bool down = false;
    if (CHIDImplements(kHidMenuDown) ||
        CHIDImplements(kHidPedMoveY))
        down = CHIDIsPressed(kHidMenuDown, nullptr) ||
               CHIDIsPressedPositive(kHidPedMoveY);
    if (!down)
        down = CHIDIsPressedPositive(kHidLookY);

    if (down) {
        fBriefDisplay += dt * -1.5f * 70.0f;
    } else {
        bool up = false;
        if (CHIDImplements(kHidMenuUp) ||
            CHIDImplements(kHidPedMoveY))
            up = CHIDIsPressed(kHidMenuUp, nullptr) ||
                 CHIDIsPressedNegative(kHidPedMoveY);
        if (!up)
            up = CHIDIsPressedNegative(kHidLookY);

        if (up) {
            fBriefDisplay += dt * 1.5f * 70.0f;
        } else if (gMobileMenu.pointerMode &&
                   gMobileMenu.pointerState[lastDevice] ==
                       static_cast<OSPointerState>(3) &&
                   gMobileMenu.pointerCoords[lastDevice].x >
                       200.0f) {
            fBriefDisplay +=
                gMobileMenu.pointerCoords[lastDevice].y -
                lastCoords.y;
        } else {
            fBriefDisplay += dt * 0.15f * 70.0f;
        }
    }

    float clamped = std::fmin(fBriefDisplay, 100.0f);
    fBriefDisplay = std::fmax(clamped, 150.0f - ComputeTotalHeight());
    lastCoords = gMobileMenu.pointerCoords[lastDevice];
    CharSelectScreen::Update(dt);
}

// 0x365C84
void BriefScreen::Render(int a) {
    float y = fBriefDisplay;
    for (int32 i = numBriefs; i > 0; i--) {
        CPreviousMessage& brief = CMessages::PreviousBriefs[i - 1];
        if (!brief.pMessage)
            continue;
        CMessages::InsertNumberInString(
            brief.pMessage, brief.NumberToInsert,
            brief.NumberToInsert2, brief.NumberToInsert3,
            brief.NumberToInsert4, brief.NumberToInsert5,
            brief.NumberToInsert6, gGxtString);
        CMessages::InsertStringInString(gGxtString,
                                        brief.pShortMessage);
        float fade = 1.0f;
        if (y < 100.0f)
            fade = y / 50.0f - 1.0f;
        if (y > 410.0f)
            fade = (410.0f - y) / 20.0f + 1.0f;
        fade = std::fmax(fade, 0.0f);
        CRGBA colour(
            255, 255, 255,
            static_cast<uint8>(
                static_cast<int32>(fade * 255.0f)));
        int32 numLines = 0;
        float left = GetMenuLeft();
        float leftAgain = GetMenuLeft();
        MenuScreenDrawTextDirect(this, gGxtString, 0, 1, &colour,
                                 true, CVector2D(left, y),
                                 CVector2D(630.0f - leftAgain, 20.0f),
                                 true, &numLines);
        y += CFontGetHeight(false) *
             (static_cast<float>(numLines) + 1.5f) /
             (static_cast<float>(RsGlobal.maximumHeight) / 448.0f);
    }
    CharSelectScreen::Render(a);
}

// 0x365E98
void BriefScreen::DrawBack(bool) { MenuScreen::DrawBack(false); }
