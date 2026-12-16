#include "WidgetRegionResponse.h"

#include "WidgetReplay.h" // ResponseWidgetActive at +0xB0

// CWidgetRegionResponse, reversed from libGTASA.so arm64
// 0x3828DC..0x382B08 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.
//
// Widget indices (names from the CTouchInterface::WidgetIDs
// DWARF enum in HUD/TouchInterface.h, TERAMATI there; that
// header cannot be included here, see
// WidgetRegionResponse.h): 157 WIDGET_RESPONSE (this widget,
// passed to IsDoubleTapped/IsReleased), 159 WIDGET_REPLAY.

namespace responseext {
// CTouchInterface statics not declared on the minimal
// CTouchInterface in HUD/Widget.h (bool = b in the mangling,
// TERAMATI). WidgetIDs is an int-sized enum, so int32 here
// keeps the same calling convention.
bool IsDoubleTapped(int32 id, bool showEffect, int32 priority)
    asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi");
bool IsReleased(int32 id, CVector2D* coords, int32 priority)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
// FindPlayerPed(int) 0x4EFAE0; returns CPed*, only passed on.
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
// CPed::GetHeadAndFootPositions(CVector&, CVector&, bool)
// 0x59F4C4 (bool = b, TERAMATI).
void GetHeadAndFootPositions(void* ped, CVector& head,
                             CVector& foot, bool flag)
    asm("_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b");
// CSprite::CalcScreenCoors(RwV3d const&, RwV3d*, float*,
// float*, bool, bool) 0x6E9DF8; RwV3d is layout-identical to
// CVector (three floats, TERAMATI).
bool CalcScreenCoors(CVector const& pos, CVector* screen,
                     float* scaleX, float* scaleY, bool a, bool b)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
// CTimer::ms_fTimeStep 0xBDC580 (float, TERAMATI).
extern float ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
} // namespace responseext

// 0x3828DC. Flags 8, mapping HID_MAPPING_UNKNOWN (TERAMATI
// immediates; flag bit 8 has no named constant in this TU's
// DWARF, BELUM TERBUKTI what it means). Both tapped flags
// start false (one strh at 0xA4, TERAMATI).
CWidgetRegionResponse::CWidgetRegionResponse(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 8, HID_MAPPING_UNKNOWN),
      m_bTapped(false), m_bDoubleTapped(false) {}

// 0x382918. Function-local statics bWait/bTapped/fTimer
// (0x8EA1E8/0x8EA1E9/0x8EA1EC, TERAMATI from nm) carry the
// tap state across frames and across instances (quirk).
// The region update runs first, then m_bEnabled is mirrored
// into the replay widget's ResponseWidgetActive with NO
// null check (quirk, TERAMATI: widgets[159] dereferenced
// unchecked) before the enabled/player early-outs. A double
// tap sets m_bDoubleTapped and clears the static bTapped; a
// single tap is only reported (m_bTapped) on a later frame
// once bWait has timed out after 0.33s of
// ms_fTimeStep/50 units (TERAMATI constants). IsReleased
// (re)arms bWait+bTapped. Finally the screen rect is
// rebuilt around the player head/foot screen positions via
// a persistent static CRect (0x85EBA4, TERAMATI): left =
// head.x, top = foot.y, right = foot.x, bottom = head.y
// (TERAMATI store order; the head/foot axis pairing is the
// original's, kept as-is). FindPlayerPed is called a second
// time for the rect and its result is NOT null-checked
// (quirk, TERAMATI).
void CWidgetRegionResponse::Update() {
    static bool bWait;
    static bool bTapped;
    static float fTimer;

    CWidgetRegion::Update();
    static_cast<CWidgetReplay*>(
        CTouchInterface::m_pWidgets[159])
        ->ResponseWidgetActive = m_bEnabled;
    if (!m_bEnabled)
        return;
    if (!responseext::FindPlayerPed(-1))
        return;

    m_bTapped = false;
    m_bDoubleTapped = false;
    if (responseext::IsDoubleTapped(157, false, 1)) {
        bTapped = false;
        m_bDoubleTapped = true;
        if (bWait == true)
            goto waitTimer;
    } else if (bWait) {
    waitTimer:
        fTimer += responseext::ms_fTimeStep / 50.0f;
        // b.le in the original: a NaN timer also resets.
        if (!(fTimer <= 0.33f)) {
            fTimer = 0.0f;
            bWait = false;
        }
    } else if (bTapped == true) {
        bTapped = false;
        m_bTapped = true;
    }

    if (responseext::IsReleased(157, nullptr, 1)) {
        bWait = true;
        bTapped = true;
    }

    CVector headPos;
    CVector footPos;
    CVector headScreen;
    CVector footScreen;
    responseext::GetHeadAndFootPositions(
        responseext::FindPlayerPed(-1), headPos, footPos, true);
    if (!responseext::CalcScreenCoors(headPos, &headScreen,
                                      nullptr, nullptr, true,
                                      true))
        return;
    if (!responseext::CalcScreenCoors(footPos, &footScreen,
                                      nullptr, nullptr, true,
                                      true))
        return;

    static CRect rect;
    rect.left = headScreen.x;
    rect.top = footScreen.y;
    rect.right = footScreen.x;
    rect.bottom = headScreen.y;
    SetScreenRect(rect);
}

// 0x382AD4. Empty (single ret, TERAMATI); the base/region
// Draw is NOT called (quirk).
void CWidgetRegionResponse::Draw() {}
