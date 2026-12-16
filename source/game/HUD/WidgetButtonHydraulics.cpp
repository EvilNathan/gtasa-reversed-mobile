#include "WidgetButtonHydraulics.h"

#include <cmath>

// CWidgetButtonHydraulics, reversed from libGTASA.so arm64
// 0x3748A8..0x374E34 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib"); // 0x4EFDEC
void* PadGetPad(int32 pad) asm("_ZN4CPad6GetPadEi"); // 0x4DB628
bool PadGetExitVehicle(void* pad)
    asm("_ZN4CPad14GetExitVehicleEv"); // 0x4DD7E8
int32 HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
CVector2D TouchGetTouchDelta(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi"); // 0x37185C
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
extern float TimerMsFTimeStep
    asm("_ZN6CTimer12ms_fTimeStepE"); // 0xBDC580
} // namespace ext

// File statics (TERAMATI symbol names/addresses; owning TU is
// INFERENSI from adjacency and use). nLastTouch starts at -1
// (.data initialiser, TERAMATI).
static bool bAnchorSet asm("_ZL10bAnchorSet"); // 0x8D8EAC
static bool bMovementDetected
    asm("_ZL17bMovementDetected");              // 0x8D8EAD
static int32 nLastTouch asm("_ZL10nLastTouch") = -1; // 0x85EBA0

// 0x3748A8. Button flags hardcoded to BUTTON_FLAGS_TURNS_RED
// (1), widget flags 0 (base forces CIRCULAR|PRESERVE_ASPECT),
// mapping HID_MAPPING_LOCK_HYDRAULICS (85) (TERAMATI
// immediates). fRadians/fCurRadians start at pi, anchor/point
// at zero; the lock sprite is textured "lock", forced.
CWidgetButtonHydraulics::CWidgetButtonHydraulics(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 0,
                    HID_MAPPING_LOCK_HYDRAULICS),
      m_eHydraulicState(INACTIVE),
      m_bLocked(false),
      m_bHasHydraulics(false),
      fRadians(3.1415927410125732f),
      fCurRadians(3.1415927410125732f),
      vCurrAnchor(0.0f, 0.0f),
      vCurrPoint(0.0f, 0.0f) {
    SetTexture(m_SpriteLock, const_cast<char*>("lock"), true);
}

// 0x374920. Nothing at all (not even the base draw) without
// hydraulics. When locked, m_RectScreen is shrunk IN PLACE by
// a quarter of its size on each side (TERAMATI quirk: every
// Draw shrinks it again, and the right/bottom insets are
// computed from the already-shrunk left/top), then the lock
// sprite is drawn into it white at the widget alpha, with no
// texture null check.
void CWidgetButtonHydraulics::Draw() {
    if (!m_bHasHydraulics)
        return;
    CWidgetButton::Draw();
    if (!m_bLocked)
        return;
    m_RectScreen.left =
        m_RectScreen.left +
        std::fabs(m_RectScreen.right - m_RectScreen.left) * 0.25f;
    m_RectScreen.top =
        m_RectScreen.top -
        std::fabs(m_RectScreen.top - m_RectScreen.bottom) * 0.25f;
    m_RectScreen.right =
        m_RectScreen.right -
        std::fabs(m_RectScreen.right - m_RectScreen.left) * 0.25f;
    m_RectScreen.bottom =
        m_RectScreen.bottom +
        std::fabs(m_RectScreen.top - m_RectScreen.bottom) * 0.25f;
    ext::SpriteDraw(m_SpriteLock, m_RectScreen,
                    CRGBA(255, 255, 255, m_Color.a));
}

// 0x3749D0. The vehicle flag byte at +0x4BA bit 1 marks a
// hydraulics-capable vehicle (TERAMATI offset/bit; field name
// BELUM TERBUKTI, cf. WidgetRegionHydraulics). Without one,
// locked/has/state clear and Update returns. GetExitVehicle
// clears the same three but falls through (TERAMATI quirk).
// A release toggles the lock (touch input only after a tap
// within 0.42s; other input types toggle unconditionally),
// unlocking also clearing the state. While touched, the
// anchor is the rect centre at first touch; movement over
// 2.5px on either axis (GetTouchDelta is called once per
// axis, TERAMATI quirk) arms the angle tracking: the state is
// the 45-degree sector of atan2f(-(x-anchor.x), y-anchor.y)
// in degrees, with exact sector boundaries (and NaN) leaving
// the state unchanged. Holding the exact same angle for over
// 2s (timer in ms_fTimeStep/50 units) locks. fCurRadians is
// never written here (TERAMATI). The tail resets the shared
// touch statics once neither touched nor touch-down, clearing
// the state unless locked.
void CWidgetButtonHydraulics::Update() {
    static float fOldAngle;      // 0x8D8EB0
    static float fSameAngleTimer; // 0x8D8EB4

    CWidgetButton::Update();
    m_bHasHydraulics = true;
    void* vehicle = ext::FindPlayerVehicle(-1, false);
    if (!vehicle ||
        !(*(static_cast<uint8 const*>(vehicle) + 0x4BA) & 2)) {
        m_bLocked = false;
        m_bHasHydraulics = false;
        m_eHydraulicState = INACTIVE;
        return;
    }
    if (ext::PadGetExitVehicle(ext::PadGetPad(0))) {
        m_bLocked = false;
        m_bHasHydraulics = false;
        m_eHydraulicState = INACTIVE;
    }
    if (IsReleased(nullptr)) {
        if (ext::HIDGetInputType() != 0 ||
            GetNumTapsInTime(0.42f) >= 1) {
            bool wasLocked = m_bLocked;
            m_bLocked = !wasLocked;
            if (wasLocked)
                m_eHydraulicState = INACTIVE;
            bAnchorSet = false;
            bMovementDetected = false;
            nLastTouch = -1;
            return;
        }
    }
    if (!IsTouched(nullptr) && nLastTouch == -1)
        return;
    if (!bAnchorSet) {
        nLastTouch = m_nTouchIndex;
        vCurrAnchor = CVector2D(
            (m_RectScreen.left + m_RectScreen.right) * 0.5f,
            (m_RectScreen.top + m_RectScreen.bottom) * 0.5f);
        bAnchorSet = true;
    }
    if (std::fabs(ext::TouchGetTouchDelta(nLastTouch).x) > 2.5f ||
        std::fabs(ext::TouchGetTouchDelta(nLastTouch).y) > 2.5f)
        bMovementDetected = true;
    if (!IsTouched(nullptr) || bMovementDetected) {
        // GetTouchPosition is called once per axis (quirk).
        vCurrPoint.x =
            CTouchInterface::GetTouchPosition(nLastTouch).x;
        vCurrPoint.y =
            CTouchInterface::GetTouchPosition(nLastTouch).y;
        fRadians = std::atan2(-(vCurrPoint.x - vCurrAnchor.x),
                              vCurrPoint.y - vCurrAnchor.y);
        float degrees = fRadians * 180.0f / 3.1415927410125732f;
        if (fOldAngle == degrees) {
            fSameAngleTimer += ext::TimerMsFTimeStep / 50.0f;
            if (fSameAngleTimer > 2.0f)
                m_bLocked = true;
        } else {
            fOldAngle = degrees;
            fSameAngleTimer = 0.0f;
        }
        if (degrees < 22.5f && degrees > -22.5f)
            m_eHydraulicState = BACK_2_ACTIVE;
        else if (degrees > 22.5f && degrees < 67.5f)
            m_eHydraulicState = BACK_RIGHT_ACTIVE;
        else if (degrees > 67.5f && degrees < 112.5f)
            m_eHydraulicState = LEFT_2_ACTIVE;
        else if (degrees > 112.5f && degrees < 157.5f)
            m_eHydraulicState = FRONT_LEFT_ACTIVE;
        else if (degrees > 157.5f || degrees < -157.5f)
            m_eHydraulicState = FRONT_2_ACTIVE;
        else if (degrees > -157.5f && degrees < -112.5f)
            m_eHydraulicState = FRONT_RIGHT_ACTIVE;
        else if (degrees > -112.5f && degrees < -67.5f)
            m_eHydraulicState = RIGHT_2_ACTIVE;
        else if (degrees > -67.5f && degrees < -22.5f)
            m_eHydraulicState = BACK_LEFT_ACTIVE;
        // Exact boundaries / NaN: state unchanged (TERAMATI).
    }
    if (IsTouched(nullptr))
        return;
    if (CTouchInterface::IsTouchDown(nLastTouch))
        return;
    if (!m_bLocked)
        m_eHydraulicState = INACTIVE;
    bAnchorSet = false;
    bMovementDetected = false;
    nLastTouch = -1;
}
