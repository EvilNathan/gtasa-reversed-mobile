#include "WidgetRegionLook.h"

#include <cmath>
#include <cstring>

// CWidgetRegionLook, reversed from libGTASA.so arm64
// 0x3815DC..0x381EA0 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline. External classes are reached through raw
// offsets + asm-labelled declarations (original mangled names);
// field names at those offsets are INFERENSI unless noted.

namespace lookext {
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib");
// CPedIntelligence::GetTaskJetPack() const; this = ped+0x538.
void* GetTaskJetPack(void const* intelligence)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
// CCamera::Using1stPersonWeaponMode(); this = TheCamera.
bool Using1stPersonWeaponMode(void* camera)
    asm("_ZN7CCamera24Using1stPersonWeaponModeEv");
// CPlayerPed::GetPadFromPlayer(); CPad::bHasJetPack at +0x145.
void* GetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
// CWeaponInfo::GetWeaponInfo(eWeaponType, bool).
void* GetWeaponInfo(int32 weaponType, bool flag)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
// CPlayerPed::HandleTapToTarget(float, float, bool).
void HandleTapToTarget(void* ped, float x, float y, bool flag)
    asm("_ZN10CPlayerPed17HandleTapToTargetEffb");
// CTouchInterface::GetTouchDelta(int).
CVector2D GetTouchDelta(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
// CHID::GetInputType() (2 = gamepad, INFERENSI).
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv");

extern uint8 TheCamera[] asm("TheCamera");
// CTheScripts::pActiveScripts; script name is a char array at
// +0x10 (TERAMATI from the strcmp argument).
extern void* pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");

// RsGlobal: only the screen width field is claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth; // 0x08
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace lookext

namespace {
template <typename T> T& Field(void* p, int32 off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
bool ActiveScriptIs(char const* name) {
    return lookext::pActiveScripts &&
           std::strcmp(static_cast<char*>(lookext::pActiveScripts) +
                           0x10,
                       name) == 0;
}
} // namespace

// 0x3815DC
CWidgetRegionLook::CWidgetRegionLook(char const* textureName,
                                     WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_CAMERA_CLOSER),
      m_bLookBack(false),
      m_bDisableLookBack(false) {
    CreateHoldEffect("hud_ticks", false, CRGBA(255, 255, 255, 64),
                     false);
    m_fHoldEffectPeriod = 0.5f;
}

// 0x381654
void CWidgetRegionLook::Update() {
    CWidgetRegion::Update();

    // Widget 168 (name BELUM TERBUKTI) being touched, or this
    // widget owning the pinch zoom, resets the tap-hold timer.
    CWidget* widget168 = CTouchInterface::m_pWidgets[168];
    if ((widget168 && widget168->IsTouched(nullptr)) ||
        m_pPinchZoomWidget == this) {
        m_fTapHoldTime = 0.0f;
        if (lookext::GetInputType() != 0)
            goto camera;
    } else if (lookext::GetInputType() != 0) {
        goto camera;
    }
    // Jetpack task active: skip the camera check. FindPlayerPed
    // is re-called per dereference (quirk, TERAMATI).
    if (lookext::FindPlayerPed(-1)) {
        void* intelligence =
            Field<void*>(lookext::FindPlayerPed(-1), 0x538);
        if (intelligence &&
            lookext::GetTaskJetPack(
                Field<void*>(lookext::FindPlayerPed(-1), 0x538)))
            goto script;
    }
camera:
    if (lookext::Using1stPersonWeaponMode(lookext::TheCamera)) {
        m_fTapHoldTime = 0.0f;
    } else {
        // TheCamera.Cams[active].mode (+0x5F index, stride 0x228,
        // +0x186 uint16; names INFERENSI, offsets TERAMATI).
        uint8 activeCam = Field<uint8>(lookext::TheCamera, 0x5F);
        if (Field<uint16>(lookext::TheCamera,
                          activeCam * 0x228 + 0x186) == 0x35)
            m_fTapHoldTime = 0.0f;
    }
script:
    if (ActiveScriptIs("pool2"))
        m_fTapHoldTime = 0.0f;
    if (m_bDisableLookBack)
        m_fTapHoldTime = 0.0f;
    if (lookext::FindPlayerPed(-1) &&
        !lookext::FindPlayerVehicle(-1, false) &&
        (Field<uint8>(lookext::FindPlayerPed(-1), 0x585) & 2))
        m_fTapHoldTime = 0.0f;

    float tapTime;
    if (lookext::GetInputType() == 2) {
        tapTime = 0.0f;
        m_fTapHoldTime = 0.0f;
    } else {
        tapTime = m_fTapHoldTime;
        if (tapTime > 0.5f) {
            m_bLookBack = true;
            goto holdEffect;
        }
    }
    if (m_pInitialTouchWidget[m_nTouchIndex] != this)
        m_bLookBack = false;

holdEffect:
    if (!m_pHoldEffect)
        return;
    float progress = 0.0f;
    if (!(CHID::Implements(HID_MAPPING_CAMERA_CLOSER) &&
          CHID::IsPressed(HID_MAPPING_CAMERA_CLOSER, nullptr)) &&
        !m_bLookBack) {
        float value = tapTime + m_fHoldEffectPeriod * -0.25f;
        value = std::fmax(value, 0.0f);
        value = std::fmin(value / (m_fHoldEffectPeriod * 0.625f),
                          1.0f);
        progress = m_bEnabled ? value : 0.0f;
    }
    m_pHoldEffect->m_fProgress = progress;
    float radius =
        (float)lookext::RsGlobal.maximumWidth / 640.0f * 20.0f;
    CVector2D pos =
        CTouchInterface::GetTouchPosition(m_nTouchIndex);
    m_pHoldEffect->m_RectScreen =
        CRect(pos.x - radius, pos.y + radius, pos.x + radius,
              pos.y - radius);
}

// 0x3818A4
bool CWidgetRegionLook::IsTouched(CVector2D* coords) {
    // FindPlayerPed re-called for the pad (quirk, TERAMATI).
    bool hasJetPack = false;
    if (lookext::FindPlayerPed(-1)) {
        void* pad =
            lookext::GetPadFromPlayer(lookext::FindPlayerPed(-1));
        hasJetPack = Field<uint8>(pad, 0x145) != 0;
    }
    if (CHID::Implements(HID_MAPPING_LOOK_X) &&
        CHID::Implements(HID_MAPPING_LOOK_Y)) {
        if (!coords)
            return true;
        CHID::IsPressed(HID_MAPPING_LOOK_X, &coords->x);
        CHID::IsPressed(HID_MAPPING_LOOK_Y, &coords->y);
        coords->x *= 128.0f;
        coords->y *= 128.0f;
        return true;
    }
    if (coords && (hasJetPack || !m_bLookBack) &&
        m_pPinchZoomWidget != this) {
        CVector2D delta = lookext::GetTouchDelta(m_nTouchIndex);
        coords->x = std::fmin(std::fmax(delta.x * 5.0f, -128.0f),
                              128.0f);
        coords->y = std::fmin(std::fmax(delta.y * 5.0f, -128.0f),
                              128.0f);
    }
    return m_pInitialTouchWidget[m_nTouchIndex] == this &&
           m_pPinchZoomWidget != this;
}

// 0x3819EC
void CWidgetRegionLook::OnInitialTouch() {
    CWidget::OnInitialTouch(); // skips CWidgetRegion (TERAMATI)
    m_bDisableLookBack = false;
    if (!CTouchInterface::IsTouchDown(m_nTouchIndex))
        return;
    for (int32 i = 0; i < 190; i++) {
        CWidget* widget = CTouchInterface::m_pWidgets[i];
        if (!widget || !widget->IsButton() ||
            !widget->GetEnabled())
            continue;
        // GetTouchPosition called twice, first x only (quirk).
        // Distance is compared to the full rect width, not half
        // (quirk, TERAMATI).
        CRect const& rect = widget->m_RectScreen;
        float dx = CTouchInterface::GetTouchPosition(m_nTouchIndex)
                       .x -
                   (rect.left + rect.right) * 0.5f;
        CVector2D pos =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        float dy = pos.y - (rect.top + rect.bottom) * 0.5f;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < std::fabs(rect.right - rect.left)) {
            m_bDisableLookBack = true;
            return;
        }
    }
}

// 0x381AC8
void CWidgetRegionLook::OnReleasedTouch() {
    CVector2D pos =
        CTouchInterface::GetTouchPosition(m_nTouchIndex);
    CVector2D const& anchor = m_vecTouchAnchor[m_nTouchIndex];
    if (std::fabs(pos.x - anchor.x) >= SWIPE_DISTANCE)
        return;
    pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
    if (std::fabs(pos.y - anchor.y) >= SWIPE_DISTANCE)
        return;
    void* ped = lookext::FindPlayerPed(-1);
    if (!ped)
        return;
    // Current weapon slot/type (ped+0x8DC int8, array ped+0x730
    // stride 0x20; offsets TERAMATI).
    int8 slot = Field<int8>(ped, 0x8DC);
    int32 weaponType =
        Field<int32>(ped, slot * 0x20 + 0x730);
    void* weaponInfo = lookext::GetWeaponInfo(weaponType, true);
    if (!(Field<uint8>(weaponInfo, 0x18) & 1))
        return;
    int32 pedState = Field<int32>(ped, 0x54C); // m_nPedState
    if (pedState != 0x16 && pedState != 1)
        return;
    // GetTouchPosition called twice, the first result is used
    // (quirk, TERAMATI).
    CVector2D tapPos =
        CTouchInterface::GetTouchPosition(m_nTouchIndex);
    CTouchInterface::GetTouchPosition(m_nTouchIndex);
    lookext::HandleTapToTarget(ped, tapPos.x, tapPos.y, false);
}

// 0x381BC4. GetTouchDelta called twice, x from the first call
// and y from the second (quirk, TERAMATI).
void CWidgetRegionLook::GetWidgetValue2(float* a, float* b) {
    *a = lookext::GetTouchDelta(m_nTouchIndex).x;
    *b = lookext::GetTouchDelta(m_nTouchIndex).y;
}

// 0x381C08
bool CWidgetRegionLook::IsPinchZooming(CVector2D* coords) {
    if (ActiveScriptIs("barb"))
        return false;
    if (CHID::Implements(HID_MAPPING_CAMERA_FARTHER))
        return CHID::IsReleased(HID_MAPPING_CAMERA_FARTHER);
    return CWidget::IsPinchZooming(coords);
}

// 0x381C7C
bool CWidgetRegionLook::IsHeldDown() {
    // Second FindPlayerPed result dereferenced unchecked
    // (quirk, TERAMATI). Ped state 50 = in vehicle (INFERENSI).
    if (lookext::FindPlayerPed(-1) &&
        Field<int32>(lookext::FindPlayerPed(-1), 0x54C) == 50) {
        if (CHID::Implements(HID_MAPPING_VEHICLE_LOOK_LEFT) &&
            CHID::Implements(HID_MAPPING_VEHICLE_LOOK_RIGHT) &&
            CHID::IsPressed(HID_MAPPING_VEHICLE_LOOK_LEFT,
                            nullptr) &&
            CHID::IsPressed(HID_MAPPING_VEHICLE_LOOK_RIGHT,
                            nullptr))
            return true;
        if (CHID::Implements(HID_MAPPING_VEHICLE_LOOK_BACK) &&
            CHID::IsPressed(HID_MAPPING_VEHICLE_LOOK_BACK,
                            nullptr))
            return true;
        return m_bLookBack;
    }
    if (CHID::Implements(HID_MAPPING_CAMERA_CLOSER) &&
        CHID::IsPressed(HID_MAPPING_CAMERA_CLOSER, nullptr))
        return true;
    return m_bLookBack;
}

// 0x381D34
bool CWidgetRegionLook::IsSwipedLeft() {
    if (CHID::Replaces(HID_MAPPING_PREV_TARGET))
        return CHID::IsReleased(HID_MAPPING_PREV_TARGET);
    if (CHID::Implements(HID_MAPPING_PREV_TARGET) &&
        CHID::IsReleased(HID_MAPPING_PREV_TARGET))
        return true;
    return CWidget::IsSwipedLeft();
}

// 0x381D98
bool CWidgetRegionLook::IsSwipedRight() {
    if (CHID::Replaces(HID_MAPPING_NEXT_TARGET))
        return CHID::IsReleased(HID_MAPPING_NEXT_TARGET);
    if (CHID::Implements(HID_MAPPING_NEXT_TARGET) &&
        CHID::IsReleased(HID_MAPPING_NEXT_TARGET))
        return true;
    return CWidget::IsSwipedRight();
}

// 0x381DFC. this is unused (TERAMATI).
void CWidgetRegionLook::DrawHelpIcon(char const* name, float x,
                                     float y, float z,
                                     int32 type) {
    HIDMapping mapping =
        std::strstr(name, "widget_look_left")
            ? HID_MAPPING_VEHICLE_LOOK_LEFT
            : HID_MAPPING_VEHICLE_LOOK_RIGHT;
    CHID::DrawHelpIcon(name, mapping, x, y, z, type, false);
}
