#include "HIDTemplate.h"

#include "../Core/Pad.h"        // CPad (canonical)
#include "../Core/Placeable.h"  // CPlaceable/CMatrix (canonical)
#include "../Core/PlayerInfo.h" // CPlayerInfo (canonical)
#include "../Core/Timer.h"      // CTimer (canonical)

// The three HID.h-DWARF free functions (see HIDTemplate.h for
// evidence, layout and quirks). Status: reversed, NOT yet
// verified on device. Globals/classes whose canonical headers
// cannot be included next to HID.h (TouchInterface.h,
// MobileSettings.h via SelectScreen/MobileMenu, Camera.h,
// World.h's partial CPlayerInfo, Renderer.h, CarCtrl.h,
// EntryExitManager.h) are reached through asm-labelled
// externs with the original mangled names, per repo
// convention; they dedupe at link time on integration.

// CTouchInterface::CreateAll() 0x36D0C8, via PLT 0x229250.
void TouchInterfaceCreateAll()
    asm("_ZN15CTouchInterface9CreateAllEv");
// SaveTelemetry() 0x36BE9C, via PLT 0x22AB00.
void SaveTelemetryExt() asm("_Z13SaveTelemetryv");
// CEntryExitManager::GetPositionRelativeToOutsideWorld
// (CVector&) 0x3CC0E4, via PLT 0x2223A0.
void GetPositionRelativeToOutsideWorld(CVector& pos)
    asm("_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector");

// oldDisablePlayerControls (UInt16 file static, 0x8BEAF4);
// defined in MobileMenuImplFree.cpp, not redefined here.
extern uint16 oldDisablePlayerControls
    asm("_ZL24oldDisablePlayerControls");
// MobileSettings::settings (0x8BEB38); +0x60 is
// settings[MS_DrawDistance].value (entry 2, 0x28 stride,
// value at +0x10).
extern char ext_MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE");
// CRenderer::ms_lodDistScale (0x886364).
extern float ext_ms_lodDistScale
    asm("_ZN9CRenderer15ms_lodDistScaleE");
// CWorld::Players[2] (0xBDC738) / PlayerInFocus (0xBDCAE8).
extern CPlayerInfo ext_Players[2] asm("_ZN6CWorld7PlayersE");
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
// CCarCtrl::bCarsGeneratedAroundCamera (0x97684D, byte).
extern uint8 ext_bCarsGeneratedAroundCamera
    asm("_ZN8CCarCtrl26bCarsGeneratedAroundCameraE");
// TheCamera (0xBBA8D0); only its CPlaceable head is read.
extern CPlaceable ext_TheCamera asm("TheCamera");

namespace {

// Slot selection shared by FindPlayerPed and the existence
// check in FindPlayerCentreOfWorldForMap (TERAMATI): a
// second HID instance forces slot 1, ignoring the argument.
int32 PlayerSlot(int32 player) {
    if (CHID::currentInstanceIndex == 1)
        return 1;
    return player < 0 ? ext_PlayerInFocus : player;
}

// CPlaceable position as inlined in the original:
// m_pMat ? m_pMat->t (+0x30) : m_transform.m_translate.
CVector PlaceablePosition(const CPlaceable* placeable) {
    if (placeable->m_pMat)
        return CVector(placeable->m_pMat->tx, placeable->m_pMat->ty,
                       placeable->m_pMat->tz);
    return placeable->m_transform.m_translate;
}

} // namespace

void Menu_SwitchOffToGame() { // 0x3682F0
    if (CHID::m_pInstance[0])
        CHID::m_nDeadFrames = 1;

    static bool bInitWidgets; // 0x8BEAF6
    if (!bInitWidgets) {
        TouchInterfaceCreateAll();
        bInitWidgets = true;
    }

    CPad::GetPad(0)->Clear(false, true);
    CPad::GetPad(0)->ClearKeyBoardHistory();
    CPad::GetPad(0)->ClearMouseHistory();
    CTimer::EndUserPause();
    CTimer::Update();
    SaveTelemetryExt();
    CPad::GetPad(0)->JustOutOfFrontEnd = 1;
    CPad::GetPad(0)->LastTimeTouched = 0;
    CPad::GetPad(1)->LastTimeTouched = 0;
    CPad::GetPad(0)->DisablePlayerControls = oldDisablePlayerControls;

    const int32 drawDistance = *reinterpret_cast<const int32*>(
        ext_MobileSettings_settings + 0x60);
    ext_ms_lodDistScale =
        0.875f + static_cast<float>(drawDistance) * 0.875f * 0.01f;
}

CPed* FindPlayerPed(int32 player) { // 0x4EFAE0
    return reinterpret_cast<CPed*>(ext_Players[PlayerSlot(player)].pPed);
}

CVector FindPlayerCentreOfWorldForMap(int32 player) { // 0x4F05A8
    if (!ext_Players[PlayerSlot(player)].pPed)
        return CVector(0.0f, 0.0f, 0.0f);

    const CPlaceable* entity;
    if (ext_bCarsGeneratedAroundCamera) {
        entity = &ext_TheCamera;
    } else {
        // Asymmetry quirk: no currentInstanceIndex forcing here.
        const int32 index = player < 0 ? ext_PlayerInFocus : player;
        if (ext_Players[index].pRemoteVehicle) {
            entity = reinterpret_cast<const CPlaceable*>(
                ext_Players[index].pRemoteVehicle);
        } else {
            const uint8* focusPed = reinterpret_cast<const uint8*>(
                ext_Players[ext_PlayerInFocus].pPed);
            const void* vehicle = nullptr;
            // bInVehicle: byte +0x585 bit 0; m_pMyVehicle +0x708.
            if (focusPed && (focusPed[0x585] & 0x01))
                vehicle = *reinterpret_cast<void* const*>(focusPed + 0x708);
            entity = reinterpret_cast<const CPlaceable*>(
                vehicle ? vehicle
                        : static_cast<const void*>(ext_Players[index].pPed));
        }
    }

    CVector pos = PlaceablePosition(entity);
    GetPositionRelativeToOutsideWorld(pos);
    return pos;
}
