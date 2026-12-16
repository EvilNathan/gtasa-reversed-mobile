#include "WidgetVitalStats.h"

#include <cmath>
#include <cstdio>
#include <strings.h>

// CWidgetVitalStats, reversed from libGTASA.so arm64
// 0x3893BC..0x389BFC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
// FindPlayerPed/Vehicle: not yet reversed (declarations only in
// the repo); bool arg mangles b (TERAMATI).
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib");

extern char TheText asm("TheText");     // 0xCA0888
extern char gString[] asm("gString");   // 0xBC0CE8
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");

// CWorld::Players (0xBDC738, stride 0x1D8, pPed at +0) and
// PlayerInFocus (0xBDCAE8), TERAMATI.
struct PlayerInfo {
    void* pPed; // 0x00
    uint8 pad08[0x1D8 - 0x08];
};
extern PlayerInfo Players[2] asm("_ZN6CWorld7PlayersE");
extern uint8 PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");

// CPed fields used here (offsets TERAMATI; names from the
// reversed Peds/Ped.h).
struct Ped {
    uint8 pad000[0x538];
    void* m_pPedIntelligence; // 0x538
    uint8 pad540[0x730 - 0x540];
    struct WeaponSlot {
        int32 m_eWeaponType; // +0x00
        uint8 pad04[32 - 4];
    } m_WeaponSlots[13]; // 0x730, stride 32
    uint8 pad8D0[0x8DC - 0x8D0];
    int8 m_nCurrentWeapon; // 0x8DC
};
static_assert(sizeof(Ped::WeaponSlot) == 32, "weapon slot stride");

// CVehicle field used here (offset TERAMATI; name from the
// reversed Vehicles/Vehicle.h).
struct Vehicle {
    uint8 pad000[0x738];
    int32 m_vehicleType; // 0x738
};

void* GetTaskSwim(void const* pedIntelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");

extern uint8 CurrentDay asm("_ZN6CClock10CurrentDayE"); // 0xBBBC1E

float GetStatValue(uint16 stat) asm("_ZN6CStats12GetStatValueEt");
extern float StatReactionValue[] asm("_ZN6CStats17StatReactionValueE");
int32 GetSkillStatIndex(int32 weaponType)
    asm("_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType");

float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb"); // bool mangles b
void FontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
// uint8 args mangle h, int8 progressAdd mangles a (TERAMATI).
void DrawBarChart(float x, float y, uint16 width, uint8 height,
                  float percentage, int8 progressAdd,
                  uint8 drawPercentage, uint8 drawBorder,
                  CRGBA colour1, CRGBA colour2)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
} // namespace ext

// 0x3893BC. Base flags 0, HID mapping unknown; fade rate raised
// to 2048 (from the base default) so the panel fades fast
// (TERAMATI).
CWidgetVitalStats::CWidgetVitalStats(char const* textureName,
                                     WidgetPosition const& pos)
    : CWidget(textureName, pos, 0, HID_MAPPING_UNKNOWN) {
    m_fFadeRate = 2048.0f;
}

// 0x3893FC.
void CWidgetVitalStats::Update() {
    CWidget::Update();
    ManageAlpha();
}

// 0x389420. Six stat rows (five when the last row would be
// neither lung capacity nor current-weapon skill) over two
// gradient panels, with a "FEH_STA" title and a "DAY_%d" label.
// Quirks kept (all TERAMATI): FindPlayerPed/Vehicle are called
// again after their null checks and the later results are
// dereferenced unchecked; weapon type 32 is remapped to 28;
// the row-label font scale only ever shrinks across the
// measuring loop and is not reset per row; no RenderFontBuffer
// after the rows; the alpha values are (int)(alpha/255 * 120),
// * 220 and * 255, truncated.
void CWidgetVitalStats::Draw() {
    uint8 alpha = m_Color.a;
    if (!alpha)
        return;

    int32 weaponType = 0;
    if (ext::FindPlayerPed(-1)) {
        ext::Ped* ped =
            static_cast<ext::Ped*>(ext::FindPlayerPed(-1));
        weaponType =
            ped->m_WeaponSlots[ped->m_nCurrentWeapon].m_eWeaponType;
    }
    if (weaponType == 32)
        weaponType = 28;

    char const* labels[6] = {"STAT068", "STAT022", "STAT023",
                             "STAT021", "STAT025", "STAT225"};
    int32 stats[6] = {64, 22, 23, 21, 25, 225};

    if (ext::FindPlayerVehicle(-1, false)) {
        int32 vehicleType = static_cast<ext::Vehicle*>(
                                ext::FindPlayerVehicle(-1, false))
                                ->m_vehicleType;
        if (vehicleType != 4) {
            vehicleType = static_cast<ext::Vehicle*>(
                              ext::FindPlayerVehicle(-1, false))
                              ->m_vehicleType;
            if (vehicleType != 3) {
                vehicleType = static_cast<ext::Vehicle*>(
                                  ext::FindPlayerVehicle(-1, false))
                                  ->m_vehicleType;
                if (vehicleType == 9) {
                    labels[1] = "STAT229";
                    stats[1] = 229;
                } else {
                    vehicleType =
                        static_cast<ext::Vehicle*>(
                            ext::FindPlayerVehicle(-1, false))
                            ->m_vehicleType;
                    labels[1] =
                        vehicleType == 10 ? "STAT230" : "STAT160";
                    stats[1] = vehicleType == 10 ? 230 : 160;
                }
                goto vehicleDone;
            }
        }
        labels[1] = "STAT223";
        stats[1] = 223;
    }
vehicleDone:

    int32 numRows = 6;
    {
        ext::Ped* ped = static_cast<ext::Ped*>(
            ext::Players[ext::PlayerInFocus].pPed);
        if (!ext::GetTaskSwim(ped->m_pPedIntelligence)) {
            if ((uint32)(weaponType - 22) > 10)
                numRows = 5;
            else
                labels[5] = "CURWSKL";
        }
    }

    float left = m_RectScreen.left;
    float top = m_RectScreen.top;
    float right = m_RectScreen.right;
    float bottom = m_RectScreen.bottom;
    float headerBottom =
        bottom + std::fabs(top - bottom) * 0.2f;
    float alphaFrac = (float)alpha / 255.0f;
    int32 alpha120 = (int32)(alphaFrac * 120.0f);
    int32 alpha220 = (int32)(alphaFrac * 220.0f);

    ext::DrawRect4(CRect(left, headerBottom, right, bottom),
                   CRGBA(0, 0, 0, (uint8)alpha120),
                   CRGBA(0, 0, 0, (uint8)alpha120),
                   CRGBA(0, 0, 0, (uint8)alpha220),
                   CRGBA(0, 0, 0, (uint8)alpha220));

    float height = std::fabs(top - bottom);
    float rowsTop =
        headerBottom + std::fmax(height * 0.01f, 2.0f);
    float rowsBottom =
        rowsTop + ((float)numRows / 6.0f) * height;
    ext::DrawRect4(CRect(left, rowsBottom, right, rowsTop),
                   CRGBA(0, 0, 0, (uint8)alpha120),
                   CRGBA(0, 0, 0, (uint8)alpha220),
                   CRGBA(0, 0, 0, (uint8)alpha220),
                   CRGBA(0, 0, 0, (uint8)alpha220));

    float inset = std::fabs(rowsBottom - rowsTop) * 0.075f;
    CFont::SetFontStyle(0);
    CFont::SetOrientation(1);
    CFont::SetEdge(1);
    int32 alpha255 = (int32)(alphaFrac * 255.0f);
    CFont::SetColor(CRGBA(255, 255, 255, (uint8)alpha255));
    CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)alpha255));
    CFont::SetProportional(1);
    CFont::SetScale(std::fabs(headerBottom - bottom) * 0.035f);
    float titleY = (headerBottom + bottom) * 0.5f -
                   ext::FontGetHeight(false) * 0.5f;
    CFont::PrintString(left + inset, titleY,
                       ext::TextGet(&ext::TheText, "FEH_STA"));
    ext::FontRenderFontBuffer();

    CFont::SetOrientation(2);
    CFont::SetFontStyle(2);
    CFont::SetScale(std::fabs(headerBottom - bottom) * 0.0275f);
    std::sprintf(ext::gString, "DAY_%d", ext::CurrentDay);
    float dayY = (headerBottom + bottom) * 0.5f -
                 ext::FontGetHeight(false) * 0.5f;
    CFont::PrintString(right - inset, dayY,
                       ext::TextGet(&ext::TheText, ext::gString));
    ext::FontRenderFontBuffer();

    float rowHeight =
        std::fabs(rowsBottom - rowsTop - 2.0f * inset) /
        (float)numRows;
    float scale = rowHeight * 0.04f;
    CFont::SetScale(scale);
    CFont::SetOrientation(1);
    float labelX = left + inset;
    float labelWidth = std::fabs(right - inset - labelX);
    float halfLabelWidth = labelWidth * 0.5f;
    CFont::SetWrapx(labelX + halfLabelWidth);
    for (int32 i = 0; i < numRows; i++) {
        uint16* text = ext::TextGet(&ext::TheText, labels[i]);
        float textWidth = ext::FontGetStringWidth(text, 1, 0);
        if (textWidth > halfLabelWidth) {
            scale *= halfLabelWidth / textWidth;
            CFont::SetScale(scale);
        }
    }

    float barX = (float)(int32)(labelX + labelWidth * 0.55f);
    uint16 barWidth = (uint16)(int32)(labelWidth * 0.44f);
    float rowsInnerTop = rowsTop + inset;
    for (int32 i = 0; i < numRows; i++) {
        float percentage =
            ext::GetStatValue((uint16)stats[i]) / 1000.0f * 100.0f;
        if (i == 5 && ::strcasecmp(labels[5], "CURWSKL") == 0) {
            int32 skillStat = ext::GetSkillStatIndex(weaponType);
            float reactionA =
                ext::StatReactionValue[skillStat - 23];
            float reactionB =
                ext::StatReactionValue[skillStat - 57];
            float value = ext::GetStatValue((uint16)skillStat);
            float fraction;
            if (value > 999.0f) {
                fraction = 1.0f;
            } else {
                float denom = reactionA * reactionB;
                float level = std::floor(
                    (ext::StatReactionValue[skillStat - 57] *
                         0.1f +
                     value) /
                    denom);
                fraction = denom / 1000.0f * level;
            }
            percentage = fraction * 100.0f;
        }
        float y = rowsInnerTop + rowHeight * (float)i +
                  (rowHeight - ext::FontGetHeight(false)) * 0.5f;
        CFont::PrintString(labelX, y,
                           ext::TextGet(&ext::TheText, labels[i]));
        float barY = (float)(int32)(y + 2.0f);
        uint8 barHeight =
            (uint8)(int32)(ext::FontGetHeight(false) - 2.0f);
        ext::DrawBarChart(barX, barY, barWidth, barHeight,
                          percentage, 0, 0, 1,
                          CRGBA(200, 200, 200, (uint8)alpha255),
                          CRGBA(0, 0, 0, 0));
    }
}

// 0x389BF0.
char const* CWidgetVitalStats::GetName() {
    return "Vital Stats";
}
