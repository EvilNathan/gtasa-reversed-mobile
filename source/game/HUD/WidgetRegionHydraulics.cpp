#include "WidgetRegionHydraulics.h"

#include <cmath>
#include <cstring>

// CWidgetRegionHydraulics, reversed from libGTASA.so arm64
// 0x384024..0x384804 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace hydraext {
// External symbols under their original mangled names. Field
// offsets read through them: vehicle+0x32 int16 model index and
// vehicle+0x4BA flag byte (bit 1 tested), ped+0x585 flag byte
// (bit 0 tested), active script name at +0x10 (all TERAMATI
// offsets; field names BELUM TERBUKTI).
void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
extern void* pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");

template <typename T>
T At(void const* base, uintptr_t offset) {
    return *reinterpret_cast<T const*>(
        static_cast<uint8 const*>(base) + offset);
}
} // namespace hydraext

// File statics (TERAMATI symbol names bFirstTouchIsDown /
// bSecondTouchIsDown at 0x8EA1F6/0x8EA1F7; owning TU is
// INFERENSI from adjacency and use).
static bool bFirstTouchIsDown asm("_ZL17bFirstTouchIsDown");
static bool bSecondTouchIsDown asm("_ZL18bSecondTouchIsDown");

// 0x384024. Flags 0, mapping HID_MAPPING_LOOK_X (28, TERAMATI
// immediates; quirk: not a hydraulics mapping). The inlined
// ResetHydraulicRegion runs before m_bLocked is cleared in the
// original, so it reads an uninitialised m_bLocked (TERAMATI);
// the state was already zeroed by the member stores, so
// initialising m_bLocked first here is unobservable. Textures:
// base sprite "fadeinbox", lock sprite "lock", both forced
// (TERAMATI).
CWidgetRegionHydraulics::CWidgetRegionHydraulics(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_LOOK_X),
      m_bActive(false),
      m_eHydraulicState(INACTIVE),
      m_fDeltaX(0.0f),
      m_fDeltaY(0.0f),
      m_fFade(0.0f),
      OldTouchPosition(0.0f, 0.0f),
      m_bLocked(false) {
    ResetHydraulicRegion();
    SetTexture(m_Sprite, const_cast<char*>("fadeinbox"), true);
    SetTexture(m_SpriteLock, const_cast<char*>("lock"), true);
}

// 0x384788 (D2) / 0x3847BC (D0): destroys m_SpriteLock, then
// ~CWidget directly (CWidgetRegion dtor inline-empty).
CWidgetRegionHydraulics::~CWidgetRegionHydraulics() {}

// 0x3840F4. Fade decays at -0.5/s in double, floored at 0.075f
// (TERAMATI constants and operation order). A locked region
// keeps its hydraulic state (TERAMATI).
void CWidgetRegionHydraulics::ResetHydraulicRegion() {
    m_bActive = false;
    m_fDeltaX = 0.0f;
    m_fDeltaY = 0.0f;
    m_fFade = (float)std::fmax(
        m_fElapsedTime * -0.5 + (double)m_fFade, (double)0.075f);
    OldTouchPosition = CVector2D(0.0f, 0.0f);
    if (!m_bLocked)
        m_eHydraulicState = INACTIVE;
}

// 0x384144. No base-class draw (TERAMATI): when enabled, the
// fade sprite is drawn as a width-wide, 0.625*width tall rect
// centred on m_RectScreen's x-range with its top at
// m_RectScreen.top, white at alpha (int)(m_fFade * 255). The
// lock rect (top-left square, side 0.175*width) is recomputed
// into m_RectLock every Draw and drawn red (255,0,0,122) when
// locked, else white at the fade alpha (TERAMATI constants).
void CWidgetRegionHydraulics::Draw() {
    if (!m_bEnabled)
        return;

    float width = std::fabs(m_RectScreen.right - m_RectScreen.left);
    float centreX = (m_RectScreen.left + m_RectScreen.right) * 0.5f;
    float left = centreX - width * 0.5f;
    // Right edge goes through double in the original (TERAMATI).
    float right =
        (float)((double)centreX + (double)width * 0.5);
    float bottom = m_RectScreen.top + width * -0.625f;
    int32 alpha = (int32)(m_fFade * 255.0f);

    hydraext::SpriteDraw(
        m_Sprite, CRect(left, m_RectScreen.top, right, bottom),
        CRGBA(255, 255, 255, (uint8)alpha));

    float lockSide = width * 0.175f;
    m_RectLock = CRect(left, m_RectScreen.top, left + lockSide,
                       m_RectScreen.top - lockSide);
    if (m_bLocked)
        hydraext::SpriteDraw(m_SpriteLock, m_RectLock,
                             CRGBA(255, 0, 0, 122));
    else
        hydraext::SpriteDraw(
            m_SpriteLock, m_RectLock,
            CRGBA(255, 255, 255, (uint8)alpha));
}

// 0x38426C. The main body only runs in a hydraulics-capable
// vehicle: flag bit 1 at vehicle+0x4BA, or model index
// (vehicle+0x32) in {0x196, 0x1BB, 0x1E6, 0x208, 0x20D, 0x212,
// 0x213, 0x250} (TERAMATI immediates/jump table; model names
// BELUM TERBUKTI). For models {0x196, 0x1BB, 0x1E6, 0x20D,
// 0x213} the swipe directions are used as-is, otherwise both
// are negated (TERAMATI; reason INFERENSI: mirrored install).
// The tail (reset unless touched outside the "lowgame" script,
// unlock when disabled, touch-static cleanup) runs on every
// path (TERAMATI).
void CWidgetRegionHydraulics::Update() {
    CWidgetRegion::Update();

    void* vehicle = hydraext::FindPlayerVehicle(-1, false);
    bool capable = false;
    bool unflipped = false;
    if (vehicle) {
        if (hydraext::At<uint8>(vehicle, 0x4BA) & 2) {
            capable = true;
        } else {
            switch (hydraext::At<int16>(vehicle, 0x32)) {
            case 0x196:
            case 0x1BB:
            case 0x1E6:
            case 0x20D:
            case 0x213:
                unflipped = true;
                capable = true;
                break;
            case 0x208:
            case 0x212:
            case 0x250:
                capable = true;
                break;
            default:
                break;
            }
        }
    }

    if (capable) {
        // Record touches 0/1, then on release inside the lock
        // rect (both the touch anchor and the last recorded
        // position) toggle m_bLocked (TERAMATI). The negated
        // comparisons preserve the original's NaN behaviour:
        // a NaN anchor fails the top test, a NaN last position
        // passes it (TERAMATI branch shapes).
        auto recordTouch = [this](int32 index, bool& flag) {
            if (CTouchInterface::IsTouchDown(index)) {
                flag = true;
                vLastTouchPos[index] =
                    CTouchInterface::GetTouchPosition(index);
            }
        };
        auto checkRelease = [this](int32 index, bool& flag) {
            if (CTouchInterface::IsTouchDown(index) || flag != true)
                return;
            CVector2D const& anchor = m_vecTouchAnchor[index];
            CVector2D const& last = vLastTouchPos[index];
            if (!(anchor.x < m_RectLock.left) &&
                !(anchor.x > m_RectLock.right) &&
                !(anchor.y < m_RectLock.bottom) &&
                anchor.y <= m_RectLock.top &&
                !(last.x < m_RectLock.left) &&
                !(last.x > m_RectLock.right) &&
                !(last.y < m_RectLock.bottom) &&
                !(last.y > m_RectLock.top))
                m_bLocked = !m_bLocked;
            flag = false;
        };
        recordTouch(0, bFirstTouchIsDown);
        recordTouch(1, bSecondTouchIsDown);
        checkRelease(0, bFirstTouchIsDown);
        checkRelease(1, bSecondTouchIsDown);

        if (IsTouched(nullptr)) {
            m_fFade = (float)std::fmin(
                (double)m_fFade + m_fElapsedTime * 2.0, 0.25);
            if (m_bActive) {
                CVector2D pos = CTouchInterface::GetTouchPosition(
                    m_nTouchIndex);
                float deltaX = pos.x - OldTouchPosition.x;
                float deltaY = pos.y - OldTouchPosition.y;
                // Dead zone 10 px per axis (TERAMATI); the
                // stored deltas are the raw values.
                int32 dirX = std::fabs(deltaX) > 10.0f
                                 ? (deltaX > 0.0f ? 1 : -1)
                                 : 0;
                int32 dirY = std::fabs(deltaY) > 10.0f
                                 ? (deltaY > 0.0f ? 1 : -1)
                                 : 0;
                if (!unflipped) {
                    dirX = -dirX;
                    dirY = -dirY;
                }
                m_fDeltaX = deltaX;
                m_fDeltaY = deltaY;
                // (dirX, dirY) -> state; (0, 0) stores nothing,
                // leaving the previous state (quirk, TERAMATI).
                static const int32 kStates[9] = {
                    FRONT_LEFT_ACTIVE, LEFT_2_ACTIVE,
                    BACK_LEFT_ACTIVE,  FRONT_2_ACTIVE,
                    INACTIVE,          BACK_2_ACTIVE,
                    FRONT_RIGHT_ACTIVE, RIGHT_2_ACTIVE,
                    BACK_RIGHT_ACTIVE,
                };
                int32 state = kStates[(dirX + 1) * 3 + (dirY + 1)];
                if (state != INACTIVE)
                    m_eHydraulicState = state;
                OldTouchPosition = pos;
            } else {
                ResetHydraulicRegion();
                // FindPlayerPed is called twice, the second
                // result dereferenced unchecked (TERAMATI).
                if (hydraext::FindPlayerPed(-1) &&
                    (hydraext::At<uint8>(
                         hydraext::FindPlayerPed(-1), 0x585) &
                     1)) {
                    if (CoordsAreInsideWidget(m_vecTouchAnchor[0],
                                              false)) {
                        m_bActive = true;
                        OldTouchPosition = m_vecTouchAnchor[0];
                    } else if (CoordsAreInsideWidget(
                                   m_vecTouchAnchor[1], false)) {
                        m_bActive = true;
                        OldTouchPosition = m_vecTouchAnchor[1];
                    }
                }
            }
        }
    }

    // Tail, every path (TERAMATI): reset when not touched, or
    // when touched while the active script is "lowgame" (name
    // at script+0x10). IsTouched is re-queried here even after
    // the main body ran (quirk, TERAMATI).
    if (!IsTouched(nullptr) ||
        (hydraext::pActiveScripts &&
         std::strcmp(static_cast<char const*>(
                         hydraext::pActiveScripts) +
                         0x10,
                     "lowgame") == 0))
        ResetHydraulicRegion();
    if (!m_bEnabled)
        m_bLocked = false;
    if (!CTouchInterface::IsTouchDown(0)) {
        bFirstTouchIsDown = false;
        vLastTouchPos[0] = CVector2D(0.0f, 0.0f);
    }
    if (!CTouchInterface::IsTouchDown(1)) {
        bSecondTouchIsDown = false;
        vLastTouchPos[1] = CVector2D(0.0f, 0.0f);
    }
}
