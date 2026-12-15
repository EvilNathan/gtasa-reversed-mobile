#include "WidgetRegionSprint.h"

#include <cmath>

// CWidgetRegionSprint, reversed from libGTASA.so arm64
// 0x383514..0x383A98 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace sprintext {
// External symbols under their original mangled names. Field
// offsets read through them: ped+0x538 intelligence and
// ped+0x540 player data with m_fSprintEnergy at +0x24
// (INFERENSI, same offsets Pad.cpp / PlayerInfo.h claim);
// mod_Buoyancy+0x74 water height (INFERENSI, same offset
// Ped.cpp reads).
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* GetTaskSwim(void const* intelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* GetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int16 GetPedWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int16 GetPedWalkUpDown(void* pad)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
struct RwV3d {
    float x, y, z;
};
void GetTransformedBonePosition(void* ped, RwV3d& pos, uint32 bone,
                                bool flag)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
float GetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
void SpriteDrawUV(CSprite2d& sprite, CRect const& rect,
                  CRGBA const& colour, float u1, float v1, float u2,
                  float v2, float u3, float v3, float u4, float v4)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");

// RsGlobal: only the screen size fields are claimed (TERAMATI:
// int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");

// mod_Buoyancy: only the water height float is claimed.
struct BuoyancyType {
    uint8 pad00[0x74];
    float waterHeight; // 0x74
};
extern BuoyancyType mod_Buoyancy asm("mod_Buoyancy");

template <typename T>
T& At(void* base, uintptr_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}
} // namespace sprintext

// 0x383514. Flags 0, mapping HID_MAPPING_SPRINT (TERAMATI
// immediates). Quirk (TERAMATI): m_fSprintEnergyPercentage is
// NOT initialised here; Update fills it. Flag bit 8 (no named
// constant in this TU's DWARF) is OR-ed in after the textures.
CWidgetRegionSprint::CWidgetRegionSprint(char const* textureName,
                                         WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_SPRINT),
      m_bTouched(false),
      m_nCornerAlpha(0) {
    SetTexture(mSpriteCorner,
               const_cast<char*>("CornerGradient"), true);
    SetTexture(mSpriteCornerIcon, const_cast<char*>("sprint"),
               true);
    m_nFlags |= 8;
}

// 0x3839FC (D2) / 0x383A40 (D0): destroys mSpriteCornerIcon then
// mSpriteCorner, then ~CWidget directly (CWidgetRegion dtor
// inline-empty).
CWidgetRegionSprint::~CWidgetRegionSprint() {}

// 0x3835B0. The icon texture follows the swim task every frame
// (TERAMATI; FindPlayerPed result dereferenced unchecked for
// the intelligence). While touched and the ped is walking, the
// corner alpha fades in, unless the bone-5 position (seeded
// {0,0,0.1}) is below the water height, in which case the alpha
// is left untouched entirely (quirk, TERAMATI). Otherwise it
// fades out. FindPlayerPed/GetPadFromPlayer are re-called for
// every check (quirk, TERAMATI). Rates 0.39f in / -0.69f out,
// clamped 0..100 (TERAMATI constants).
void CWidgetRegionSprint::Update() {
    CWidgetRegion::Update();

    void* ped = sprintext::FindPlayerPed(-1);
    void* swim = sprintext::GetTaskSwim(
        sprintext::At<void*>(ped, 0x538));
    SetTexture(mSpriteCornerIcon,
               const_cast<char*>(swim ? "hud_swim" : "sprint"),
               false);

    bool skipAlpha = false;
    bool fadeIn = false;
    if (CTouchInterface::IsTouchDown(m_nTouchIndex)) {
        if (m_bTouched && sprintext::FindPlayerPed(-1)) {
            if (sprintext::GetPedWalkLeftRight(
                    sprintext::GetPadFromPlayer(
                        sprintext::FindPlayerPed(-1))) != 0 ||
                sprintext::GetPedWalkUpDown(
                    sprintext::GetPadFromPlayer(
                        sprintext::FindPlayerPed(-1))) != 0) {
                sprintext::RwV3d bone{0.0f, 0.0f, 0.1f};
                sprintext::GetTransformedBonePosition(
                    sprintext::FindPlayerPed(-1), bone, 5, false);
                if (bone.z < sprintext::mod_Buoyancy.waterHeight)
                    skipAlpha = true;
                else
                    fadeIn = true;
            }
        }
    } else {
        m_bTouched = false;
    }

    if (!skipAlpha) {
        double delta = m_fElapsedTime * (double)m_fFadeRate;
        if (fadeIn) {
            m_nCornerAlpha = (int32)std::fmin(
                (float)((double)m_nCornerAlpha +
                        delta * (double)0.39f),
                100.0f);
        } else {
            m_nCornerAlpha = (int32)std::fmax(
                (float)((double)m_nCornerAlpha +
                        delta * (double)-0.69f),
                0.0f);
        }
    }

    // Ability 7 = STAT_MODIFIER_SPRINT_ENERGY (TERAMATI
    // immediate; name from Stats.h DWARF).
    if (sprintext::FindPlayerPed(-1)) {
        float modifier = sprintext::GetFatAndMuscleModifier(7);
        void* playerData = sprintext::At<void*>(
            sprintext::FindPlayerPed(-1), 0x540);
        float energy = sprintext::At<float>(playerData, 0x24);
        m_fSprintEnergyPercentage =
            (energy + 150.0f) / (modifier + 150.0f);
    }
}

// 0x383774. Skips CWidgetRegion::OnInitialTouch (TERAMATI: it
// calls CWidget::OnInitialTouch directly).
void CWidgetRegionSprint::OnInitialTouch() {
    CWidget::OnInitialTouch();
    m_bTouched = true;
}

// 0x38379C. With a HID sprint mapping the base touch test
// decides; otherwise the latched m_bTouched does and coords is
// ignored (TERAMATI).
bool CWidgetRegionSprint::IsTouched(CVector2D* coords) {
    if (CHID::Implements(HID_MAPPING_SPRINT))
        return CWidget::IsTouched(coords);
    return m_bTouched;
}

// 0x3837E0. Quirk (TERAMATI): double-tap is the JUMP mapping's
// release, not sprint's.
bool CWidgetRegionSprint::IsDoubleTapped() {
    if (CHID::Implements(HID_MAPPING_JUMP))
        return CHID::IsReleased(HID_MAPPING_JUMP);
    return CWidget::IsDoubleTapped();
}

// 0x38381C. Nothing beyond the region draw when disabled or
// corner alpha < 2 (TERAMATI). The icon is drawn in two bands
// split by the sprint-energy percentage (white below the split
// in UV terms, 153/204/153 above it, alpha cornerAlpha*2.55
// truncated to a byte), then the corner gradient at raw
// cornerAlpha in the bottom-right eighth of the screen width
// (TERAMATI constants; the corner rect's bottom also uses the
// width-derived size, quirk).
void CWidgetRegionSprint::Draw() {
    CWidgetRegion::Draw();
    if (!m_bEnabled)
        return;
    if (m_nCornerAlpha < 2)
        return;

    float width = (float)sprintext::RsGlobal.maximumWidth;
    float height = (float)sprintext::RsGlobal.maximumHeight;
    float cornerWidth = width * 0.1f;
    float topInner = height + height * -0.02f;
    float pct = m_fSprintEnergyPercentage;
    float splitY = (float)((double)topInner -
                           (1.0 - (double)pct) *
                               (double)cornerWidth);
    float right = width + width * -0.015f;
    float left = right - cornerWidth;
    float bottomWhite = splitY - cornerWidth * pct;

    sprintext::SpriteDrawUV(
        mSpriteCornerIcon, CRect(left, splitY, right, bottomWhite),
        CRGBA(255, 255, 255,
              (uint8)(int32)((float)m_nCornerAlpha * 2.55f)),
        0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
        m_fSprintEnergyPercentage, 1.0f,
        m_fSprintEnergyPercentage);
    sprintext::SpriteDrawUV(
        mSpriteCornerIcon, CRect(left, topInner, right, splitY),
        CRGBA(0x99, 0xCC, 0x99,
              (uint8)(int32)((float)m_nCornerAlpha * 2.55f)),
        0.0f, m_fSprintEnergyPercentage, 1.0f,
        m_fSprintEnergyPercentage, 0.0f, 1.0f, 1.0f, 1.0f);

    float cornerSize = width * 0.125f;
    sprintext::SpriteDraw(
        mSpriteCorner,
        CRect(width - cornerSize, height, width,
              height - cornerSize),
        CRGBA(255, 255, 255, (uint8)m_nCornerAlpha));
}
