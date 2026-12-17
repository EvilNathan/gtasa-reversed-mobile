#include "ControllerConfig.h"
#include <cstring>

// CControllerConfigManager, reversed from libGTASA.so arm64
// 0x4C241C..0x4C9DFC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device.
//
// Layout/enums/signatures: DWARF of the locked build (TERAMATI).
// Other classes are reached through asm-labelled declarations with
// the original mangled names + raw offsets; no layout is invented
// for them. What the raw FrontEndMenuManager/gMobileMenu/TheCamera/
// ped fields mean in their owning classes is INFERENSI until those
// classes are reversed; the offsets and comparisons are TERAMATI.
//
// Quirks preserved (TERAMATI): SaveSettings/LoadSettings/
// ReinitControls ignore `this` and use the global ControlsManager;
// SetMouseButtonAssociatedWithAction does not ResetSettingOrder
// first (SetControllerKey... does); InitDefaultControlConfigMouse
// ignores its bool; AffectPadFromMouse discards
// GetIsMouseButtonDown's result and never dispatches ButtonDown;
// mouse getters call CPad::GetPad(0) and discard the result;
// PED_LOCK_TARGET's name is assigned twice; actions 28/53/58 get
// no name; widget actions default to rsF8 (0x3F0) on keyboard.

namespace ccext { // external symbols, original mangled names
int KeyboardPressed(int key) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
int KeyboardIsDown(int key) asm("_Z18LIB_KeyboardIsDown13OSKeyboardKey");
int RsKeyToOSWKey(int key) asm("_Z13RsKeyToOSWKey10RsKeyCodes"); // 100 = invalid
GxtChar* TextGet(void* text, const char* key) asm("_ZN5CText3GetEPKc");
extern char g_theText[] asm("TheText"); // 0xCA0888
void FileWrite(uint64 file, char* buf, int size)
    asm("_ZN8CFileMgr5WriteEyPci");
void FileReadBytes(uint64 file, char* buf, int size)
    asm("_ZN8CFileMgr9ReadBytesEyPci");
void FileSeek(uint64 file, int offset, int whence)
    asm("_ZN8CFileMgr4SeekEyii");
void OSFileRead(void* file, void* buf, int size) asm("_Z11OS_FileReadPvS_i");
int GetGxtStringLength(GxtChar* s)
    asm("_ZN9CMessages18GetGxtStringLengthEPt");
void GxtStringCopy(GxtChar* dst, GxtChar* src, uint16 size)
    asm("_ZN9CMessages13GxtStringCopyEPtS0_t");
void AsciiToGxtChar(const char* src, GxtChar* dst)
    asm("_Z14AsciiToGxtCharPKcPt");
void InsertNumberInString(GxtChar* src, int a, int b, int c, int d, int e,
                          int f, GxtChar* dst)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
void* FindPlayerVehicle(int id, bool b) asm("_Z17FindPlayerVehicleib");
void* FindPlayerPed(int id) asm("_Z13FindPlayerPedi");
int16 FontCharacterCode(uint8 c) asm("_ZN5CFont14character_codeEh");
CMouseControllerState MouseGetSetUp(void* helper)
    asm("_ZN24CMousePointerStateHelper13GetMouseSetUpEv");
extern char g_mouseHelper[] asm("MousePointerStateHelper"); // 0xC1DE3C
extern char g_frontEnd[] asm("FrontEndMenuManager");        // 0xC1DE40
extern char g_mobileMenu[] asm("gMobileMenu");              // 0x8BE780
extern char g_theCamera[] asm("TheCamera");                 // 0xBBA8D0
extern char g_allValidWinJoys[] asm("AllValidWinJoys");     // 0xD3D644
extern char g_topLineEmptyFile[] asm("TopLineEmptyFile");   // 0x88CD10
} // namespace ccext
using namespace ccext;

CControllerConfigManager ControlsManager; // 0xBBBC28

namespace {

template <typename T> T at(const void* p, int off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(p) + off);
}

uint32 blankValue(eControllerType type) {
    return type < MOUSE ? uint32(rsNULL) : 0;
}
bool specialJoy() { // TERAMATI ids at AllValidWinJoys+8/+0xC
    return at<int32>(g_allValidWinJoys, 8) == 0x3427 &&
           at<int32>(g_allValidWinJoys, 0xC) == 0x1190;
}
int32 frontEndLayout() { return at<int32>(g_frontEnd, 0x44); }
uint8 frontEndA0() { return at<uint8>(g_frontEnd, 0xA0); }
bool menuClear() { // gMobileMenu fields both zero (TERAMATI)
    return at<int32>(g_mobileMenu, 0x24) == 0 &&
           at<void*>(g_mobileMenu, 0x30) == nullptr;
}

// Mouse button 1..7 -> CMouseControllerState byte offset (TERAMATI).
const int8 kMouseByte[8] = {-1, 0, 2, 1, 3, 4, 5, 6};

void stickAxis(int16& axis, bool& bothDown, int16 value) {
    if (!bothDown)
        axis = value;
    else {
        axis = 0;
        bothDown = true;
    }
}
void stickAxisR(int16& axis, bool& bothDown, int16 value) {
    if (axis == -value || bothDown) {
        axis = 0;
        bothDown = true;
    } else
        axis = value;
}

} // namespace

// ---- blank / clear / order ---------------------------------------------

void CControllerConfigManager::MakeControllerActionsBlank() {
    for (int t = 0; t < 4; t++)
        for (int a = 0; a < NUM_OF_CONTROLLER_ACTIONS; a++) {
            ConfigurationForAction[a][t].m_uiActionInitiator =
                blankValue(eControllerType(t));
            ConfigurationForAction[a][t].m_uiSetOrder = NO_ORDER_SET;
            ResetSettingOrder(e_ControllerAction(a));
        }
}

void CControllerConfigManager::ClearSettingsAssociatedWithAction(
    e_ControllerAction action, eControllerType type) {
    if (uint32(type) < 4) {
        ConfigurationForAction[action][type].m_uiActionInitiator =
            blankValue(type);
        ConfigurationForAction[action][type].m_uiSetOrder = NO_ORDER_SET;
    }
    ResetSettingOrder(action); // even for out-of-range type (quirk)
}

bool CControllerConfigManager::GetIsKeyBlank(int32 key,
                                             eControllerType type) {
    // Original compares unsigned (cmp w2,#2; b.lo): a negative type
    // falls through to the final return true (TERAMATI disassembly;
    // signed compare here cost 360 device-test failures).
    if (static_cast<uint32>(type) < MOUSE)
        return key == rsNULL;
    if (type == MOUSE || type == JOY_STICK)
        return key == 0;
    return true;
}

uint32 CControllerConfigManager::GetNumOfSettingsForAction(
    e_ControllerAction action) {
    uint32 n = 0;
    for (int t = 0; t < 4; t++)
        if (!GetIsKeyBlank(
                int32(ConfigurationForAction[action][t].m_uiActionInitiator),
                eControllerType(t)))
            n++;
    return n;
}

void CControllerConfigManager::ResetSettingOrder(e_ControllerAction action) {
    for (int target = FIRST; target <= FOURTH; target++) {
        bool present = false;
        int best = -1;
        for (int t = 0; t < 4; t++) {
            int order = ConfigurationForAction[action][t].m_uiSetOrder;
            if (order == target)
                present = true;
            else if (order > target &&
                     (best < 0 ||
                      order < ConfigurationForAction[action][best]
                                  .m_uiSetOrder))
                best = t;
        }
        if (!present && best >= 0)
            ConfigurationForAction[action][best].m_uiSetOrder =
                eContSetOrder(target);
    }
}

void CControllerConfigManager::SetControllerKeyAssociatedWithAction(
    e_ControllerAction action, int32 key, eControllerType type) {
    ResetSettingOrder(action);
    // Count includes the old value of the target slot (TERAMATI).
    uint32 count = GetNumOfSettingsForAction(action);
    ConfigurationForAction[action][type].m_uiActionInitiator = uint32(key);
    ConfigurationForAction[action][type].m_uiSetOrder =
        eContSetOrder(count + 1);
}

void CControllerConfigManager::SetMouseButtonAssociatedWithAction(
    e_ControllerAction action, int32 button) {
    // No ResetSettingOrder first, unlike the keyboard setter (quirk).
    uint32 count = GetNumOfSettingsForAction(action);
    ConfigurationForAction[action][MOUSE].m_uiActionInitiator =
        uint32(button);
    ConfigurationForAction[action][MOUSE].m_uiSetOrder =
        eContSetOrder(count + 1);
}

int32 CControllerConfigManager::GetControllerKeyAssociatedWithAction(
    e_ControllerAction action, eControllerType type) {
    return int32(ConfigurationForAction[action][type].m_uiActionInitiator);
}

int32 CControllerConfigManager::GetMouseButtonAssociatedWithAction(
    e_ControllerAction action) {
    return int32(ConfigurationForAction[action][MOUSE].m_uiActionInitiator);
}

void CControllerConfigManager::ClearSimButtonPressCheckers() {
    std::memset(m_bStickL_X_Rgh_Lft_MovementBothDown, 0, 16);
}

// ---- joy state -----------------------------------------------------------

eJOY_BUTTONS CControllerConfigManager::GetJoyButtonJustUp() {
    for (int i = 0; i < 16; i++)
        if ((m_OldJoyState & (1 << i)) && !(m_NewJoyState & (1 << i)))
            return eJOY_BUTTONS(i + 1);
    return NO_JOYBUTTONS;
}

eJOY_BUTTONS CControllerConfigManager::GetJoyButtonJustDown() {
    for (int i = 0; i < 16; i++)
        if ((m_NewJoyState & (1 << i)) && !(m_OldJoyState & (1 << i)))
            return eJOY_BUTTONS(i + 1);
    return NO_JOYBUTTONS;
}

void CControllerConfigManager::UpdateJoyButtonState(int buttons) {
    for (int i = 0; i < 17; i++)
        m_arrJoyButtonState[buttons][i] = (m_NewJoyState >> i) & 1;
}

// ---- save / load / reinit (global instance, `this` ignored) -------------

void CControllerConfigManager::SaveSettings(int file) {
    if (file == 0)
        return;
    for (int t = 0; t < 4; t++)
        for (int a = 0; a < NUM_OF_CONTROLLER_ACTIONS; a++) {
            FileWrite(uint64(file), reinterpret_cast<char*>(&a), 4);
            FileWrite(uint64(file),
                      reinterpret_cast<char*>(
                          &ControlsManager.ConfigurationForAction[a][t]),
                      8);
        }
}

bool CControllerConfigManager::LoadSettings(int file) {
    if (file == 0)
        return true;
    char buf[29];
    FileReadBytes(uint64(file), buf, 29);
    if (std::strncmp(buf, g_topLineEmptyFile, 26) == 0)
        return true;
    FileSeek(uint64(file), 0, 0);
    int version = 0;
    OSFileRead(reinterpret_cast<void*>(int64(file)), &version, 4);
    if (version < 8)
        return true;
    for (int t = 0; t < 4; t++)
        for (int a = 0; a < NUM_OF_CONTROLLER_ACTIONS; a++) {
            int index = 0;
            OSFileRead(reinterpret_cast<void*>(int64(file)), &index, 4);
            if (index != a)
                return false;
            FileSeek(uint64(file), 8, 1);
        }
    FileSeek(uint64(file), 4, 0);
    ControlsManager.MakeControllerActionsBlank();
    for (int t = 0; t < 4; t++)
        for (int a = 0; a < NUM_OF_CONTROLLER_ACTIONS; a++) {
            FileSeek(uint64(file), 4, 1);
            OSFileRead(reinterpret_cast<void*>(int64(file)),
                       &ControlsManager.ConfigurationForAction[a][t], 8);
        }
    if (ControlsManager.ConfigurationForAction[0][JOY_STICK]
            .m_uiActionInitiator == 0)
        ControlsManager.InitDefaultControlConfigJoyPad(0x20);
    return true;
}

void CControllerConfigManager::ReinitControls() {
    ControlsManager.MakeControllerActionsBlank();
    ControlsManager.InitDefaultControlConfiguration();
    CMouseControllerState setup = MouseGetSetUp(g_mouseHelper);
    ControlsManager.InitDefaultControlConfigMouse(setup, false);
}

// ---- mouse / keyboard state ----------------------------------------------

void CControllerConfigManager::StoreMouseButtonState(eMouseButtons button,
                                                     bool down) {
    if (uint32(button - 1) < 7)
        reinterpret_cast<uint8*>(&CPad::PCTempMouseControllerState)
            [kMouseByte[button]] = down & 1;
}

bool CControllerConfigManager::GetIsMouseButtonDown(RsKeyCodes button) {
    if (uint32(button - 1) >= 7)
        return false;
    CPad::GetPad(0); // result discarded (quirk)
    return reinterpret_cast<uint8*>(&CPad::NewMouseControllerState)
               [kMouseByte[button]] != 0;
}

bool CControllerConfigManager::GetIsMouseButtonUp(RsKeyCodes button) {
    if (uint32(button - 1) >= 7)
        return false; // invalid is false, not true (quirk)
    CPad::GetPad(0);
    return reinterpret_cast<uint8*>(&CPad::NewMouseControllerState)
               [kMouseByte[button]] == 0;
}

bool CControllerConfigManager::GetIsMouseButtonJustUp(RsKeyCodes button) {
    if (uint32(button - 1) >= 7)
        return false;
    CPad::GetPad(0);
    if (reinterpret_cast<uint8*>(&CPad::NewMouseControllerState)
            [kMouseByte[button]] != 0)
        return false;
    CPad::GetPad(0);
    return reinterpret_cast<uint8*>(&CPad::OldMouseControllerState)
               [kMouseByte[button]] != 0;
}

bool CControllerConfigManager::GetIsKeyboardKeyDown(RsKeyCodes key) {
    int os = RsKeyToOSWKey(key);
    return os != 100 && KeyboardIsDown(os) != 0;
}

bool CControllerConfigManager::GetIsKeyboardKeyJustDown(RsKeyCodes key) {
    int os = RsKeyToOSWKey(key);
    return os != 100 && KeyboardPressed(os) != 0;
}

// ---- joy in config menus ---------------------------------------------------

namespace {
void updateJoyMenu(int32 button, int pad, int16 value) {
    if (button == 0)
        return;
    CPad* p = CPad::GetPad(pad);
    if (!p)
        return;
    CControllerState& s = p->PCTempJoyState;
    switch (button) {
    case 5: s.LeftShoulder2 = value; break;
    case 6: s.RightShoulder2 = value; break;
    case 7: s.LeftShoulder1 = value; break;
    case 8: s.RightShoulder1 = value; break;
    case 9: s.Select = value; break;
    case 10: s.ShockButtonL = value; break;
    case 11: s.ShockButtonR = value; break;
    case 12:
        if (pad == 1)
            s.Start = value;
        break;
    case 13: s.DPadUp = value; break;
    case 14: s.DPadRight = value; break;
    case 15: s.DPadDown = value; break;
    case 16: s.DPadLeft = value; break;
    default: break;
    }
    // Face buttons rotate on the special joystick (TERAMATI).
    if (specialJoy()) {
        switch (button) {
        case 1: s.ButtonTriangle = value; break;
        case 2: s.ButtonCircle = value; break;
        case 3: s.ButtonCross = value; break;
        case 4: s.ButtonSquare = value; break;
        default: break;
        }
    } else {
        switch (button) {
        case 1: s.ButtonCircle = value; break;
        case 2: s.ButtonCross = value; break;
        case 3: s.ButtonSquare = value; break;
        case 4: s.ButtonTriangle = value; break;
        default: break;
        }
    }
}
} // namespace

void CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown(int32 button,
                                                                 int pad) {
    updateJoyMenu(button, pad, 255);
}

void CControllerConfigManager::UpdateJoyInConfigMenus_ButtonUp(int32 button,
                                                               int pad) {
    updateJoyMenu(button, pad, 0);
}

// ---- affect controller state -----------------------------------------------

namespace {
bool matches(const CControllerConfigManager& m, e_ControllerAction a,
             eControllerType t, int32 key) {
    return int32((m.ConfigurationForAction[a] + t)->m_uiActionInitiator) ==
           key;
}
} // namespace

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_Driving(
    int32 key, eControllerType type, CControllerState& s) {
    if (matches(*this, VEHICLE_FIREWEAPON, type, key)) s.ButtonCircle = 255;
    if (matches(*this, VEHICLE_FIREWEAPON_ALT, type, key))
        s.LeftShoulder1 = 255;
    if (matches(*this, VEHICLE_LOOKBEHIND, type, key)) {
        s.LeftShoulder2 = 255;
        s.RightShoulder2 = 255;
    }
    if (matches(*this, VEHICLE_LOOKLEFT, type, key)) s.LeftShoulder2 = 255;
    if (matches(*this, VEHICLE_LOOKRIGHT, type, key)) s.RightShoulder2 = 255;
    if (matches(*this, VEHICLE_MOUSELOOK, type, key))
        s.m_bVehicleMouseLook = 255;
    if (matches(*this, VEHICLE_HORN, type, key)) s.ShockButtonL = 255;
    if (matches(*this, VEHICLE_HANDBRAKE, type, key)) s.RightShoulder1 = 255;
    if (matches(*this, VEHICLE_ACCELERATE, type, key)) s.ButtonCross = 255;
    if (matches(*this, VEHICLE_BRAKE, type, key)) s.ButtonSquare = 255;
    if (matches(*this, VEHICLE_STEER_UP, type, key))
        stickAxis(s.LeftStickY, m_bStickL_Up_Dwn_MovementBothDown[type], -128);
    if (matches(*this, VEHICLE_STEER_DOWN, type, key))
        stickAxis(s.LeftStickY, m_bStickL_Up_Dwn_MovementBothDown[type], 128);
    if (matches(*this, VEHICLE_STEER_LEFT, type, key))
        stickAxis(s.LeftStickX, m_bStickL_X_Rgh_Lft_MovementBothDown[type],
                  -128);
    if (matches(*this, VEHICLE_STEER_RIGHT, type, key))
        stickAxis(s.LeftStickX, m_bStickL_X_Rgh_Lft_MovementBothDown[type],
                  128);
    if (matches(*this, VEHICLE_RADIO_STATION_UP, type, key)) s.DPadUp = 255;
    if (matches(*this, VEHICLE_RADIO_STATION_DOWN, type, key))
        s.DPadDown = 255;
    if (matches(*this, VEHICLE_RADIO_TRACK_SKIP, type, key))
        s.m_bRadioTrackSkip = 255;
    if (matches(*this, TOGGLE_SUBMISSIONS, type, key)) s.ShockButtonR = 255;
    if (matches(*this, VEHICLE_TURRETLEFT, type, key))
        stickAxisR(s.RightStickX, m_bStickR_X_Rgh_Lft_MovementBothDown[type],
                   -128);
    if (matches(*this, VEHICLE_TURRETRIGHT, type, key))
        stickAxisR(s.RightStickX, m_bStickR_X_Rgh_Lft_MovementBothDown[type],
                   128);
    if (matches(*this, VEHICLE_TURRETUP, type, key)) // up is +128 (quirk)
        stickAxisR(s.RightStickY, m_bStickR_Up_Dwn_MovementBothDown[type],
                   128);
    if (matches(*this, VEHICLE_TURRETDOWN, type, key))
        stickAxisR(s.RightStickY, m_bStickR_Up_Dwn_MovementBothDown[type],
                   -128);
}

void CControllerConfigManager::
    AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(
        int32 key, eControllerType type, CControllerState& s) {
    if (matches(*this, VEHICLE_ENTER_EXIT, type, key)) s.ButtonTriangle = 255;
}

void CControllerConfigManager::
    AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnly(
        int32 key, eControllerType type, CControllerState& s) {
    CPad::GetPad(0); // result discarded (quirk)
    if (matches(*this, PED_FIREWEAPON, type, key)) s.ButtonCircle = 255;
    if (matches(*this, PED_FIREWEAPON_ALT, type, key)) s.LeftShoulder1 = 255;
    if (matches(*this, PED_LOCK_TARGET, type, key)) s.RightShoulder1 = 255;
    if (matches(*this, GO_FORWARD, type, key))
        stickAxis(s.LeftStickY, m_bStickL_Up_Dwn_MovementBothDown[type], -128);
    if (matches(*this, GO_BACK, type, key))
        stickAxis(s.LeftStickY, m_bStickL_Up_Dwn_MovementBothDown[type], 128);
    if (matches(*this, GO_LEFT, type, key))
        stickAxis(s.LeftStickX, m_bStickL_X_Rgh_Lft_MovementBothDown[type],
                  -128);
    if (matches(*this, GO_RIGHT, type, key))
        stickAxis(s.LeftStickX, m_bStickL_X_Rgh_Lft_MovementBothDown[type],
                  128);
    if (matches(*this, PED_WALK, type, key)) s.m_bPedWalk = 255;
    if (matches(*this, GROUP_CONTROL_FWD, type, key)) {
        if (s.DPadDown == 0)
            s.DPadUp = 255;
        else {
            s.DPadDown = 0;
            s.DPadUp = 0;
        }
    }
    if (matches(*this, GROUP_CONTROL_BWD, type, key)) {
        if (s.DPadUp == 0)
            s.DPadDown = 255;
        else {
            s.DPadUp = 0;
            s.DPadDown = 0;
        }
    }
    if (matches(*this, PED_1RST_PERSON_LOOK_LEFT, type, key))
        stickAxisR(s.RightStickX, m_bStickR_X_Rgh_Lft_MovementBothDown[type],
                   -128);
    if (matches(*this, PED_1RST_PERSON_LOOK_RIGHT, type, key))
        stickAxisR(s.RightStickX, m_bStickR_X_Rgh_Lft_MovementBothDown[type],
                   128);
    if (frontEndA0() == 1) {
        if (matches(*this, PED_1RST_PERSON_LOOK_UP, type, key))
            stickAxisR(s.RightStickY,
                       m_bStickR_Up_Dwn_MovementBothDown[type], 128);
        if (matches(*this, PED_1RST_PERSON_LOOK_DOWN, type, key))
            stickAxisR(s.RightStickY,
                       m_bStickR_Up_Dwn_MovementBothDown[type], -128);
    }
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_FirstPersonOnly(
    int32 key, eControllerType type, CControllerState& s) {
    if (matches(*this, PED_SNIPER_ZOOM_IN, type, key)) s.ButtonSquare = 255;
    if (matches(*this, PED_SNIPER_ZOOM_OUT, type, key)) s.ButtonCross = 255;
    if (matches(*this, PED_DUCK, type, key)) s.ShockButtonL = 255;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_ThirdPersonOnly(
    int32 key, eControllerType type, CControllerState& s) {
    if (matches(*this, PED_LOOKBEHIND, type, key)) s.ShockButtonR = 255;
    if (matches(*this, PED_JUMPING, type, key)) s.ButtonSquare = 255;
    if (matches(*this, PED_ANSWER_PHONE, type, key)) s.LeftShoulder1 = 255;
    if (matches(*this, PED_CYCLE_WEAPON_LEFT, type, key))
        s.LeftShoulder2 = 255;
    if (matches(*this, PED_CYCLE_WEAPON_RIGHT, type, key))
        s.RightShoulder2 = 255;
    if (matches(*this, PED_SPRINT, type, key)) s.ButtonCross = 255;
    if (matches(*this, PED_DUCK, type, key)) s.ShockButtonL = 255;
    if (frontEndA0() == 1 && matches(*this, VEHICLE_LOOKBEHIND, type, key))
        s.LeftShoulder1 = 255;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_AllStates(
    int32 key, eControllerType type, CControllerState& s) {
    if (matches(*this, CAMERA_CHANGE_VIEW_ALL_SITUATIONS, type, key))
        s.Select = 255;
    if (matches(*this, CONVERSATION_NO, type, key)) {
        if (s.DPadRight == 0)
            s.DPadLeft = 255;
        else {
            s.DPadLeft = 0;
            s.DPadRight = 0;
        }
    }
    if (matches(*this, CONVERSATION_YES, type, key)) {
        if (s.DPadLeft == 0)
            s.DPadRight = 255;
        else {
            s.DPadLeft = 0;
            s.DPadRight = 0;
        }
    }
    if (matches(*this, NETWORK_TALK, type, key)) s.m_bChatIndicated = 255;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonDown_DebugStuff(
    int32, eControllerType) {}
void CControllerConfigManager::AffectControllerStateOn_ButtonUp_DebugStuff(
    int32, eControllerType) {}

namespace {
// PCTemp state for a controller type; GetPad(0) is called again here
// in the original, and an out-of-range type yields a null state.
CControllerState* tempState(eControllerType type) {
    if (type < MOUSE)
        return &CPad::GetPad(0)->PCTempKeyState;
    if (type == MOUSE)
        return &CPad::GetPad(0)->PCTempMouseState;
    if (type == JOY_STICK)
        return &CPad::GetPad(0)->PCTempJoyState;
    return nullptr;
}
bool blankForAffect(int32 key, eControllerType type) {
    return (type < MOUSE && key == rsNULL) ||
           (key == 0 && (type == JOY_STICK || type == MOUSE));
}
} // namespace

void CControllerConfigManager::AffectControllerStateOn_ButtonDown(
    int32 key, eControllerType type) {
    if (blankForAffect(key, type))
        return;
    CPad* pad = CPad::GetPad(0);
    bool driving = false;
    if (FindPlayerVehicle(-1, false)) {
        void* ped = FindPlayerPed(-1);
        // pad is dereferenced before the null check below (quirk).
        if (ped && at<int32>(ped, 0x54C) == 50)
            driving = pad->DisablePlayerControls == 0;
    }
    // Active cam mode (TheCamera+0x5F index, stride 0x228, mode
    // +0x186; TERAMATI). First-person modes {7,8,16,34,46,51}.
    uint16 mode = at<uint16>(
        g_theCamera, at<uint8>(g_theCamera, 0x5F) * 0x228 + 0x186);
    bool firstPerson = mode == 7 || mode == 8 || mode == 16 || mode == 34 ||
                       mode == 46 || mode == 51;
    CControllerState* state = tempState(type);
    if (!pad)
        return;
    if (driving) {
        AffectControllerStateOn_ButtonDown_Driving(key, type, *state);
        AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(
            key, type, *state);
    } else {
        AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnly(key, type,
                                                                   *state);
        if (firstPerson) {
            AffectControllerStateOn_ButtonDown_FirstPersonOnly(key, type,
                                                              *state);
            AffectControllerStateOn_ButtonDown_AllStates(key, type, *state);
            return;
        }
        AffectControllerStateOn_ButtonDown_ThirdPersonOnly(key, type, *state);
        AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(
            key, type, *state);
    }
    AffectControllerStateOn_ButtonDown_AllStates(key, type, *state);
}

void CControllerConfigManager::AffectControllerStateOn_ButtonUp_All_Player_States(
    int32 key, eControllerType type, CControllerState& s) {
    if (matches(*this, NETWORK_TALK, type, key)) s.m_bChatIndicated = 0;
    if (matches(*this, VEHICLE_MOUSELOOK, type, key))
        s.m_bVehicleMouseLook = 0;
}

void CControllerConfigManager::AffectControllerStateOn_ButtonUp(
    int32 key, eControllerType type) {
    CControllerState* state = tempState(type);
    if (blankForAffect(key, type))
        return;
    if (CPad::GetPad(0) && menuClear())
        AffectControllerStateOn_ButtonUp_All_Player_States(key, type, *state);
}

void CControllerConfigManager::AffectPadFromKeyBoard() {
    bool blocked = CPad::m_bMapPadOneToPadTwo != 0 || !menuClear();
    for (int a = 0; a < NUM_OF_CONTROLLER_ACTIONS; a++) {
        int32 key[2] = {
            int32(ConfigurationForAction[a][KEYBOARD].m_uiActionInitiator),
            int32(ConfigurationForAction[a][OPTIONAL_EXTRA_KEY]
                      .m_uiActionInitiator)};
        bool down[2];
        for (int t = 0; t < 2; t++) {
            int os = RsKeyToOSWKey(key[t]);
            down[t] = os != 100 && KeyboardIsDown(os) != 0;
            if (down[t] && !blocked)
                AffectControllerStateOn_ButtonDown(key[t],
                                                   eControllerType(t));
        }
        // Clear chat/mouselook for the slot that is up (TERAMATI
        // structure; the original re-tests the keys and GetPad(0)).
        int up = down[0] ? (down[1] ? -1 : 1) : 0;
        if (up >= 0 && key[up] != rsNULL) {
            CPad* pad = CPad::GetPad(0);
            if (CPad::GetPad(0) && menuClear()) {
                if (matches(*this, NETWORK_TALK, eControllerType(up),
                            key[up]))
                    pad->PCTempKeyState.m_bChatIndicated = 0;
                if (matches(*this, VEHICLE_MOUSELOOK, eControllerType(up),
                            key[up]))
                    pad->PCTempKeyState.m_bVehicleMouseLook = 0;
            }
        }
    }
}

void CControllerConfigManager::AffectPadFromMouse() {
    for (int a = 0; a < NUM_OF_CONTROLLER_ACTIONS; a++) {
        int32 button =
            int32(ConfigurationForAction[a][MOUSE].m_uiActionInitiator);
        GetIsMouseButtonDown(RsKeyCodes(button)); // discarded (quirk)
        if (GetIsMouseButtonUp(RsKeyCodes(button)) && button != 0) {
            CPad* pad = CPad::GetPad(0);
            if (CPad::GetPad(0) && menuClear()) {
                if (matches(*this, NETWORK_TALK, MOUSE, button))
                    pad->PCTempMouseState.m_bChatIndicated = 0;
                if (matches(*this, VEHICLE_MOUSELOOK, MOUSE, button))
                    pad->PCTempMouseState.m_bVehicleMouseLook = 0;
            }
        }
    }
}

// ---- delete matching ---------------------------------------------------------

namespace {
void clearMatching(CControllerConfigManager& m, e_ControllerAction a,
                   int32 key, eControllerType type) {
    if (matches(m, a, type, key))
        m.ClearSettingsAssociatedWithAction(a, type);
}
} // namespace

void CControllerConfigManager::DeleteMatchingCommonControls(
    e_ControllerAction, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    const e_ControllerAction list[] = {CAMERA_CHANGE_VIEW_ALL_SITUATIONS,
                                       NETWORK_TALK, SWITCH_DEBUG_CAM_ON,
                                       TOGGLE_DPAD, TAKE_SCREEN_SHOT};
    for (auto a : list)
        clearMatching(*this, a, key, type);
}

void CControllerConfigManager::DeleteMatching3rdPersonControls(
    e_ControllerAction action, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    const e_ControllerAction list[] = {
        GO_LEFT, GO_RIGHT, GROUP_CONTROL_FWD, GROUP_CONTROL_BWD,
        CONVERSATION_NO, CONVERSATION_YES, PED_CYCLE_WEAPON_LEFT,
        PED_CYCLE_WEAPON_RIGHT, PED_JUMPING, PED_SPRINT, PED_LOOKBEHIND,
        PED_DUCK};
    for (auto a : list)
        clearMatching(*this, a, key, type);
    // PED_ANSWER_PHONE only when the FrontEnd byte is 0, or 1 with a
    // different action being bound (TERAMATI).
    if (matches(*this, PED_ANSWER_PHONE, type, key) &&
        (frontEndA0() == 0 ||
         (action != PED_FIREWEAPON_ALT && frontEndA0() == 1)))
        ClearSettingsAssociatedWithAction(PED_ANSWER_PHONE, type);
    clearMatching(*this, PED_WALK, key, type);
    if (frontEndA0() == 1)
        clearMatching(*this, VEHICLE_LOOKBEHIND, key, type);
}

void CControllerConfigManager::DeleteMatching1rst3rdPersonControls(
    e_ControllerAction action, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    if (matches(*this, PED_FIREWEAPON_ALT, type, key) &&
        (frontEndA0() == 0 ||
         (action != PED_ANSWER_PHONE && frontEndA0() == 1)))
        ClearSettingsAssociatedWithAction(PED_FIREWEAPON_ALT, type);
    const e_ControllerAction list[] = {PED_FIREWEAPON, PED_LOCK_TARGET,
                                       GO_FORWARD, GO_BACK};
    for (auto a : list)
        clearMatching(*this, a, key, type);
    if (frontEndA0() == 1) {
        const e_ControllerAction extra[] = {PED_1RST_PERSON_LOOK_LEFT,
                                            PED_1RST_PERSON_LOOK_RIGHT,
                                            PED_1RST_PERSON_LOOK_DOWN,
                                            PED_1RST_PERSON_LOOK_UP};
        for (auto a : extra)
            clearMatching(*this, a, key, type);
    }
}

void CControllerConfigManager::DeleteMatchingVehicleControls(
    e_ControllerAction, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    const e_ControllerAction list[] = {
        VEHICLE_FIREWEAPON_ALT, VEHICLE_FIREWEAPON, VEHICLE_STEER_LEFT,
        VEHICLE_STEER_RIGHT, VEHICLE_STEER_UP, VEHICLE_STEER_DOWN,
        VEHICLE_ACCELERATE, VEHICLE_BRAKE, VEHICLE_RADIO_STATION_UP,
        VEHICLE_RADIO_STATION_DOWN, VEHICLE_RADIO_TRACK_SKIP, VEHICLE_HORN,
        TOGGLE_SUBMISSIONS, VEHICLE_HANDBRAKE, VEHICLE_LOOKLEFT,
        VEHICLE_LOOKRIGHT, VEHICLE_LOOKBEHIND, VEHICLE_MOUSELOOK,
        VEHICLE_TURRETLEFT, VEHICLE_TURRETRIGHT, VEHICLE_TURRETUP,
        VEHICLE_TURRETDOWN};
    for (auto a : list)
        clearMatching(*this, a, key, type);
}

void CControllerConfigManager::DeleteMatchingVehicle_3rdPersonControls(
    e_ControllerAction, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    clearMatching(*this, VEHICLE_ENTER_EXIT, key, type);
}

void CControllerConfigManager::DeleteMatching1rstPersonControls(
    e_ControllerAction, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    clearMatching(*this, PED_SNIPER_ZOOM_IN, key, type);
    clearMatching(*this, PED_SNIPER_ZOOM_OUT, key, type);
}

eACTION_TYPE CControllerConfigManager::GetActionType(
    e_ControllerAction action) {
    // Table TERAMATI from rodata 0x74F880, actions 0..57.
    static const int8 table[58] = {
        5, 5, 1, 1, 5, 5, 5, 5, 5, 5, 3, 4, 1, 1, 1, 1, 1, 1, 2, 2,
        2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 5, 5, 2, 2, 2, 2, 2, 2,
        2, 2, 1, 1, 1, 5, 4, 1, 1, 1, 1, 5, 5, 6, 4, 4, 4, 4};
    if (uint32(action) > 57)
        return NO_ACTION_TYPE;
    return eACTION_TYPE(table[action]);
}

void CControllerConfigManager::DeleteMatchingActionInitiators(
    e_ControllerAction action, int32 key, eControllerType type) {
    if (GetIsKeyBlank(key, type))
        return;
    // Dispatch TERAMATI from the jump table at 0x74F6B0 (grouped by
    // GetActionType; FIRST_PERSON has no actions in the table).
    switch (GetActionType(action)) {
    case FIRST_THIRD_PERSON:
        DeleteMatchingCommonControls(action, key, type);
        DeleteMatching1rstPersonControls(action, key, type);
        DeleteMatching1rst3rdPersonControls(action, key, type);
        DeleteMatching3rdPersonControls(action, key, type);
        DeleteMatchingVehicle_3rdPersonControls(action, key, type);
        break;
    case THIRD_PERSON:
        DeleteMatchingCommonControls(action, key, type);
        DeleteMatching1rst3rdPersonControls(action, key, type);
        DeleteMatching3rdPersonControls(action, key, type);
        DeleteMatchingVehicle_3rdPersonControls(action, key, type);
        break;
    case IN_CAR_THIRD_PERSON:
        DeleteMatchingCommonControls(action, key, type);
        DeleteMatching1rst3rdPersonControls(action, key, type);
        DeleteMatching3rdPersonControls(action, key, type);
        DeleteMatchingVehicleControls(action, key, type);
        break;
    case COMMON_CONTROLS:
        DeleteMatchingCommonControls(action, key, type);
        DeleteMatching1rstPersonControls(action, key, type);
        DeleteMatching1rst3rdPersonControls(action, key, type);
        DeleteMatching3rdPersonControls(action, key, type);
        DeleteMatchingVehicleControls(action, key, type);
        DeleteMatchingVehicle_3rdPersonControls(action, key, type);
        break;
    case IN_CAR:
        DeleteMatchingCommonControls(action, key, type);
        DeleteMatchingVehicleControls(action, key, type);
        DeleteMatchingVehicle_3rdPersonControls(action, key, type);
        break;
    default:
        break;
    }
}

bool CControllerConfigManager::GetIsActionAButtonCombo(e_ControllerAction) {
    return false;
}

GxtChar* CControllerConfigManager::GetButtonComboText(
    e_ControllerAction action) {
    return action == VEHICLE_LOOKBEHIND ? TextGet(g_theText, "FEC_LBC")
                                        : nullptr;
}

// ---- setting text --------------------------------------------------------------
// Function-local statics keep the original mangled names. ActionText
// is memset 100 bytes in the original (TERAMATI); GxtChar[50] is
// INFERENSI from that. NewStringWithNumber sizes are BELUM TERBUKTI
// (only the addresses 0xBC0C70/0xBC0CAC are TERAMATI).

GxtChar* CControllerConfigManager::GetControllerSettingTextKeyBoard(
    e_ControllerAction action, eControllerType type) {
    static GxtChar ActionText[50];
    static GxtChar NewStringWithNumber[50];
    std::memset(ActionText, 0, 100);
    uint32 key = ConfigurationForAction[action][type].m_uiActionInitiator;
    if (key == uint32(rsNULL))
        return nullptr;
    if (key < 0x100) {
        if (key == 0x20)
            return TextGet(g_theText, "FEC_SPC");
        if (key == 0x2A)
            return TextGet(g_theText, "FEC_AST");
        if (key == 0x5E && frontEndLayout() == 2) {
            ActionText[0] = 0x7C;
            ActionText[1] = 0;
            return ActionText;
        }
        ActionText[0] = GxtChar(FontCharacterCode(uint8(key)));
        if (ActionText[0] == 0)
            ActionText[0] = GxtChar(FontCharacterCode('#'));
        ActionText[1] = 0;
        return ActionText;
    }
    const char* gxt = nullptr;
    int number = -1;
    switch (key) {
    case rsF1: case rsF2: case rsF3: case rsF4: case rsF5: case rsF6:
    case rsF7: case rsF8: case rsF9: case rsF10: case rsF11: case rsF12:
        gxt = "FEC_FNC"; number = int(key) - 1000; break;
    case rsINS: gxt = "FEC_IRT"; break;
    case rsDEL: gxt = "FEC_DLL"; break;
    case rsHOME: gxt = "FEC_HME"; break;
    case rsEND: gxt = "FEC_END"; break;
    case rsPGUP: gxt = "FEC_PGU"; break;
    case rsPGDN: gxt = "FEC_PGD"; break;
    case rsUP: gxt = "FEC_UPA"; break;
    case rsDOWN: gxt = "FEC_DWA"; break;
    case rsLEFT: gxt = "FEC_LFA"; break;
    case rsRIGHT: gxt = "FEC_RFA"; break;
    case rsNUMPAD_FRW_SLASH: gxt = "FEC_FWS"; break;
    case rsNUMPAD_STAR: gxt = "FECSTAR"; break;
    case rsNUMPAD_PLUS_SIGN: gxt = "FEC_PLS"; break;
    case rsNUMPAD_MINUS: gxt = "FEC_MIN"; break;
    case rsNUMPAD_DOT: gxt = "FEC_DOT"; break;
    case rsNUMPAD_ONE: gxt = "FEC_NMN"; number = 1; break;
    case rsNUMPAD_TWO: gxt = "FEC_NMN"; number = 2; break;
    case rsNUMPAD_THREE: gxt = "FEC_NMN"; number = 3; break;
    case rsNUMPAD_FOUR: gxt = "FEC_NMN"; number = 4; break;
    case rsNUMPAD_FIVE: gxt = "FEC_NMN"; number = 5; break;
    case rsNUMLOCK: gxt = "FEC_NLK"; break;
    case rsNUMPAD_SIX: gxt = "FEC_NMN"; number = 6; break;
    case rsNUMPAD_SEVEN: gxt = "FEC_NMN"; number = 7; break;
    case rsNUMPAD_EIGHT: gxt = "FEC_NMN"; number = 8; break;
    case rsNUMPAD_NINE: gxt = "FEC_NMN"; number = 9; break;
    case rsNUMPAD_ZERO: gxt = "FEC_NMN"; number = 0; break;
    case rsNUMPAD_ENTER: gxt = "FEC_ETR"; break;
    case rsSCROLL_LOCK: gxt = "FEC_SLK"; break;
    case rsPAUSE_BREAK: gxt = "FEC_PSB"; break;
    case rsBACKSP: gxt = "FEC_BSP"; break;
    case rsTAB: gxt = "FEC_TAB"; break;
    case rsCAPSLK: gxt = "FEC_CLK"; break;
    case rsENTER: gxt = "FEC_RTN"; break;
    case rsLSHIFT: gxt = "FEC_LSF"; break;
    case rsRSHIFT: gxt = "FEC_RSF"; break;
    case rsSHIFT: gxt = "FEC_SFT"; break;
    case rsLCTRL: gxt = "FEC_LCT"; break;
    case rsRCTRL: gxt = "FEC_RCT"; break;
    case rsLALT: gxt = "FEC_LAL"; break;
    case rsRALT: gxt = "FEC_RAL"; break;
    case rsLEFT_WINDOW_KEY: gxt = "FEC_LWD"; break;
    case rsRIGHT_WINDOW_KEY: gxt = "FEC_RWD"; break;
    case rsRIGHT_CLICK_MENU: gxt = "FEC_WRC"; break;
    default: return nullptr;
    }
    if (number < 0)
        return TextGet(g_theText, gxt);
    InsertNumberInString(TextGet(g_theText, gxt), number, -1, -1, -1, -1, -1,
                         NewStringWithNumber);
    return NewStringWithNumber;
}

GxtChar* CControllerConfigManager::GetControllerSettingTextMouse(
    e_ControllerAction action) {
    static const char* const keys[7] = {"FEC_MSL", "FEC_MSM", "FEC_MSR",
                                        "FEC_MWF", "FEC_MWB", "FEC_MXO",
                                        "FEC_MXT"};
    uint32 button =
        ConfigurationForAction[action][MOUSE].m_uiActionInitiator - 1;
    if (button > 6)
        return nullptr;
    return TextGet(g_theText, keys[button]);
}

GxtChar* CControllerConfigManager::GetControllerSettingTextJoystick(
    e_ControllerAction action) {
    static GxtChar NewStringWithNumber[50];
    uint32 button =
        ConfigurationForAction[action][JOY_STICK].m_uiActionInitiator;
    if (button == 0)
        return nullptr;
    InsertNumberInString(TextGet(g_theText, "FEC_JBO"), int(button), -1, -1,
                         -1, -1, -1, NewStringWithNumber);
    return NewStringWithNumber;
}

GxtChar* CControllerConfigManager::GetFirstKeyboardControllerText(
    e_ControllerAction action) {
    ResetSettingOrder(action);
    if (ConfigurationForAction[action][KEYBOARD].m_uiSetOrder != NO_ORDER_SET)
        return GetControllerSettingTextKeyBoard(action, KEYBOARD);
    if (ConfigurationForAction[action][OPTIONAL_EXTRA_KEY].m_uiSetOrder !=
        NO_ORDER_SET)
        return GetControllerSettingTextKeyBoard(action, OPTIONAL_EXTRA_KEY);
    return nullptr;
}

GxtChar* CControllerConfigManager::GetControllerSettingTextWithOrderNumber(
    e_ControllerAction action, eContSetOrder order) {
    if (ConfigurationForAction[action][KEYBOARD].m_uiSetOrder == order)
        return GetControllerSettingTextKeyBoard(action, KEYBOARD);
    if (ConfigurationForAction[action][OPTIONAL_EXTRA_KEY].m_uiSetOrder ==
        order)
        return GetControllerSettingTextKeyBoard(action, OPTIONAL_EXTRA_KEY);
    if (ConfigurationForAction[action][MOUSE].m_uiSetOrder == order)
        return GetControllerSettingTextMouse(action);
    if (ConfigurationForAction[action][JOY_STICK].m_uiSetOrder == order)
        return GetControllerSettingTextJoystick(action);
    return nullptr;
}

void CControllerConfigManager::GetGxtStringOfCommandKeys(uint16 command,
                                                          GxtChar* out,
                                                          uint16 length) {
    e_ControllerAction action = e_ControllerAction(command);
    GxtChar* text = nullptr;
    if (frontEndA0() == 0) {
        text = GetControllerSettingTextMouse(action);
        if (!text) {
            text = GetControllerSettingTextKeyBoard(action, KEYBOARD);
            if (!text)
                text = GetControllerSettingTextKeyBoard(
                    action, OPTIONAL_EXTRA_KEY);
            if (!text)
                text = GetControllerSettingTextJoystick(action);
            if (!text)
                text = GetControllerSettingTextMouse(action);
        }
    } else {
        text = GetControllerSettingTextJoystick(action);
        if (!text) {
            text = GetControllerSettingTextKeyBoard(action, KEYBOARD);
            if (!text)
                text = GetControllerSettingTextKeyBoard(
                    action, OPTIONAL_EXTRA_KEY);
            if (!text)
                text = GetControllerSettingTextJoystick(action);
            if (!text)
                text = GetControllerSettingTextMouse(action);
        }
    }
    uint16 textLen = text ? uint16(GetGxtStringLength(text)) : 0;
    uint16 remaining = uint16(length - textLen);
    if (remaining <= 1) {
        out[0] = 0;
        return;
    }
    uint16 i = 0;
    if (text) {
        while (i < remaining - 1 && text[i] != 0) {
            out[i] = text[i];
            i++;
        }
    } else {
        while (i < remaining - 1)
            out[i++] = 0;
    }
    out[i] = 0;
}

// ---- default configuration -----------------------------------------------------

void CControllerConfigManager::InitDefaultControlConfigMouse(
    const CMouseControllerState& state, bool) { // bool unused (quirk)
    if (state.m_bLeftButton) {
        MouseFoundInitSet = true;
        SetMouseButtonAssociatedWithAction(PED_FIREWEAPON, LEFT_MS_BUTTON);
        SetMouseButtonAssociatedWithAction(VEHICLE_FIREWEAPON, LEFT_MS_BUTTON);
    }
    if (state.m_bRightButton) {
        SetMouseButtonAssociatedWithAction(PED_LOCK_TARGET, RIGHT_MS_BUTTON);
        SetMouseButtonAssociatedWithAction(VEHICLE_MOUSELOOK,
                                           RIGHT_MS_BUTTON);
    }
    if (state.m_bMiddleButton) {
        SetMouseButtonAssociatedWithAction(VEHICLE_LOOKBEHIND,
                                           MIDDLE_MS_BUTTON);
        SetMouseButtonAssociatedWithAction(PED_LOOKBEHIND, MIDDLE_MS_BUTTON);
    }
    if (state.m_bWheelMovedUp || state.m_bWheelMovedDown) {
        SetMouseButtonAssociatedWithAction(PED_CYCLE_WEAPON_LEFT, WHEEL_MS_UP);
        SetMouseButtonAssociatedWithAction(VEHICLE_RADIO_STATION_UP,
                                           WHEEL_MS_UP);
        SetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_IN, WHEEL_MS_UP);
        SetMouseButtonAssociatedWithAction(PED_CYCLE_WEAPON_RIGHT,
                                           WHEEL_MS_DOWN);
        SetMouseButtonAssociatedWithAction(VEHICLE_RADIO_STATION_DOWN,
                                           WHEEL_MS_DOWN);
        SetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_OUT, WHEEL_MS_DOWN);
    }
}

void CControllerConfigManager::InitDefaultControlConfigJoyPad(
    uint32 buttons) {
    m_bJoyJustInitialised = true;
    if (buttons > 15)
        buttons = 16;
    // Fallthrough switch on the button count (TERAMATI): each case
    // also runs every lower case. The special joystick only changes
    // the lowest four buttons' actions.
    struct Bind {
        e_ControllerAction action;
        int32 button;
    };
    static const Bind common[] = {
        {CONVERSATION_NO, 16},      {GROUP_CONTROL_BWD, 15},
        {VEHICLE_RADIO_STATION_DOWN, 15}, {CONVERSATION_YES, 14},
        {GROUP_CONTROL_FWD, 13},    {VEHICLE_RADIO_STATION_UP, 13},
        {PED_LOOKBEHIND, 11},       {VEHICLE_LOOKBEHIND, 11},
        {TOGGLE_SUBMISSIONS, 10},   {PED_DUCK, 10},
        {CAMERA_CHANGE_VIEW_ALL_SITUATIONS, 9},
        {VEHICLE_HANDBRAKE, 8},     {PED_LOCK_TARGET, 8},
        {PED_ANSWER_PHONE, 7},      {PED_FIREWEAPON_ALT, 7},
        {VEHICLE_FIREWEAPON_ALT, 7}, {PED_CYCLE_WEAPON_RIGHT, 6},
        {VEHICLE_LOOKLEFT, 6},      {PED_CYCLE_WEAPON_LEFT, 5},
        {VEHICLE_LOOKRIGHT, 5}};
    static const Bind specialLow[] = {
        {VEHICLE_BRAKE, 4}, {PED_JUMPING, 4}, {PED_SNIPER_ZOOM_IN, 4},
        {VEHICLE_ACCELERATE, 3}, {PED_SPRINT, 3}, {PED_SNIPER_ZOOM_OUT, 3},
        {PED_FIREWEAPON, 2}, {VEHICLE_FIREWEAPON, 2},
        {VEHICLE_ENTER_EXIT, 1}};
    static const Bind normalLow[] = {
        {VEHICLE_ENTER_EXIT, 4}, {VEHICLE_BRAKE, 3}, {PED_JUMPING, 3},
        {PED_SNIPER_ZOOM_IN, 3}, {VEHICLE_ACCELERATE, 2}, {PED_SPRINT, 2},
        {PED_SNIPER_ZOOM_OUT, 2}, {PED_FIREWEAPON, 1},
        {VEHICLE_FIREWEAPON, 1}};
    if (buttons == 0)
        return;
    for (const Bind& b : common)
        if (uint32(b.button) <= buttons || (buttons == 12 && b.button == 11))
            SetControllerKeyAssociatedWithAction(b.action, b.button,
                                                 JOY_STICK);
    for (const Bind& b : (specialJoy() ? specialLow : normalLow))
        if (uint32(b.button) <= buttons)
            SetControllerKeyAssociatedWithAction(b.action, b.button,
                                                 JOY_STICK);
}

void CControllerConfigManager::InitDefaultControlConfiguration() {
    // Sequence and layout conditionals TERAMATI (FrontEnd+0x44 is
    // re-read before each conditional block in the original).
    auto set = [this](e_ControllerAction a, int32 key, eControllerType t) {
        SetControllerKeyAssociatedWithAction(a, key, t);
    };
    set(GO_FORWARD, rsUP, KEYBOARD);
    set(GO_BACK, rsDOWN, KEYBOARD);
    set(GO_LEFT, rsLEFT, KEYBOARD);
    set(GO_RIGHT, rsRIGHT, KEYBOARD);
    int32 zoomInKey;
    if (frontEndLayout() == 2) {
        set(CONVERSATION_YES, 'Z', KEYBOARD);
        zoomInKey = 'Y';
    } else {
        set(CONVERSATION_YES, 'Y', KEYBOARD);
        zoomInKey = 'X';
    }
    set(PED_SNIPER_ZOOM_IN, zoomInKey, OPTIONAL_EXTRA_KEY);
    int32 zoomOutKey;
    if (frontEndLayout() == 1) {
        set(GO_FORWARD, 'Z', OPTIONAL_EXTRA_KEY);
        set(GO_LEFT, 'Q', OPTIONAL_EXTRA_KEY);
        set(PED_CYCLE_WEAPON_LEFT, 'A', KEYBOARD);
        zoomOutKey = 'W';
    } else {
        set(GO_FORWARD, 'W', OPTIONAL_EXTRA_KEY);
        set(GO_LEFT, 'A', OPTIONAL_EXTRA_KEY);
        set(PED_CYCLE_WEAPON_LEFT, 'Q', KEYBOARD);
        zoomOutKey = 'Z';
    }
    set(PED_SNIPER_ZOOM_OUT, zoomOutKey, OPTIONAL_EXTRA_KEY);
    set(GO_BACK, 'S', OPTIONAL_EXTRA_KEY);
    set(GO_RIGHT, 'D', OPTIONAL_EXTRA_KEY);
    set(PED_CYCLE_WEAPON_RIGHT, 'E', KEYBOARD);
    set(PED_CYCLE_WEAPON_RIGHT, rsNUMPAD_ENTER, OPTIONAL_EXTRA_KEY);
    set(PED_CYCLE_WEAPON_LEFT, rsNUMPAD_DOT, OPTIONAL_EXTRA_KEY);
    set(PED_FIREWEAPON, rsNUMPAD_ZERO, KEYBOARD);
    set(PED_FIREWEAPON, rsLCTRL, OPTIONAL_EXTRA_KEY);
    set(PED_SNIPER_ZOOM_IN, rsPGUP, KEYBOARD);
    set(PED_SNIPER_ZOOM_OUT, rsPGDN, KEYBOARD);
    set(PED_FIREWEAPON_ALT, '\\', KEYBOARD);
    set(GROUP_CONTROL_FWD, 'G', KEYBOARD);
    set(GROUP_CONTROL_BWD, 'H', KEYBOARD);
    set(CONVERSATION_NO, 'N', KEYBOARD);
    set(VEHICLE_ENTER_EXIT, 'F', OPTIONAL_EXTRA_KEY);
    set(VEHICLE_ENTER_EXIT, rsENTER, KEYBOARD);
    set(CAMERA_CHANGE_VIEW_ALL_SITUATIONS, 'V', KEYBOARD);
    set(CAMERA_CHANGE_VIEW_ALL_SITUATIONS, rsHOME, OPTIONAL_EXTRA_KEY);
    set(PED_JUMPING, rsLSHIFT, KEYBOARD);
    set(PED_JUMPING, rsRCTRL, OPTIONAL_EXTRA_KEY);
    set(PED_SPRINT, ' ', KEYBOARD);
    set(PED_DUCK, 'C', KEYBOARD);
    set(PED_ANSWER_PHONE, rsTAB, KEYBOARD);
    set(PED_WALK, rsLALT, KEYBOARD);
    set(PED_LOCK_TARGET, rsDEL, KEYBOARD);
    set(PED_LOCK_TARGET, rsCAPSLK, OPTIONAL_EXTRA_KEY);
    set(PED_1RST_PERSON_LOOK_LEFT, rsNUMPAD_FOUR, KEYBOARD);
    set(PED_1RST_PERSON_LOOK_RIGHT, rsNUMPAD_SIX, KEYBOARD);
    set(PED_1RST_PERSON_LOOK_UP, rsNUMPAD_TWO, KEYBOARD);
    set(PED_1RST_PERSON_LOOK_DOWN, rsNUMPAD_EIGHT, KEYBOARD);
    set(PED_CENTER_CAMERA_BEHIND_PLAYER, '#', KEYBOARD);
    set(PED_LOOKBEHIND, rsNUMPAD_ONE, KEYBOARD);
    set(VEHICLE_STEER_UP, rsUP, KEYBOARD);
    set(VEHICLE_STEER_DOWN, rsDOWN, KEYBOARD);
    set(VEHICLE_RADIO_STATION_UP, rsINS, KEYBOARD);
    int32 accelerateKey;
    if (frontEndLayout() == 1) {
        set(VEHICLE_STEER_LEFT, 'Q', KEYBOARD);
        set(VEHICLE_LOOKLEFT, 'A', KEYBOARD);
        set(VEHICLE_RADIO_STATION_UP, '`', OPTIONAL_EXTRA_KEY);
        set(TOGGLE_SUBMISSIONS, 0xE9, KEYBOARD);
        accelerateKey = 'Z';
    } else {
        set(VEHICLE_STEER_LEFT, 'A', KEYBOARD);
        set(VEHICLE_LOOKLEFT, 'Q', KEYBOARD);
        set(VEHICLE_RADIO_STATION_UP, '4', OPTIONAL_EXTRA_KEY);
        set(TOGGLE_SUBMISSIONS, '2', KEYBOARD);
        accelerateKey = 'W';
    }
    set(VEHICLE_ACCELERATE, accelerateKey, KEYBOARD);
    set(TOGGLE_SUBMISSIONS, rsNUMPAD_PLUS_SIGN, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_FIREWEAPON, rsRCTRL, KEYBOARD);
    set(VEHICLE_FIREWEAPON, rsLALT, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_FIREWEAPON_ALT, rsLCTRL, KEYBOARD);
    set(VEHICLE_FIREWEAPON_ALT, rsNUMPAD_ZERO, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_BRAKE, 'S', KEYBOARD);
    set(VEHICLE_STEER_RIGHT, 'D', KEYBOARD);
    set(VEHICLE_STEER_LEFT, rsLEFT, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_STEER_RIGHT, rsRIGHT, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_HORN, rsCAPSLK, KEYBOARD);
    set(VEHICLE_HORN, 'H', OPTIONAL_EXTRA_KEY);
    set(VEHICLE_HANDBRAKE, ' ', KEYBOARD);
    set(VEHICLE_HANDBRAKE, rsRCTRL, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_LOOKRIGHT, 'E', KEYBOARD);
    set(VEHICLE_TURRETLEFT, rsNUMPAD_FOUR, KEYBOARD);
    set(VEHICLE_TURRETRIGHT, rsNUMPAD_SIX, KEYBOARD);
    set(VEHICLE_TURRETUP, rsNUMPAD_TWO, KEYBOARD);
    set(VEHICLE_TURRETDOWN, rsNUMPAD_EIGHT, KEYBOARD);
    set(VEHICLE_TURRETUP, rsEND, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_TURRETDOWN, rsDEL, OPTIONAL_EXTRA_KEY);
    set(VEHICLE_RADIO_TRACK_SKIP, rsF5, KEYBOARD);
    set(VEHICLE_RADIO_STATION_DOWN, rsDEL, KEYBOARD);
    set(VEHICLE_RADIO_STATION_DOWN, 'R', OPTIONAL_EXTRA_KEY);
    set(PED_CYCLE_TARGET_LEFT, '[', KEYBOARD);
    set(PED_CYCLE_TARGET_RIGHT, ']', KEYBOARD);
    for (int a = widget_camera; a < NUM_OF_CONTROLLER_ACTIONS; a++)
        set(e_ControllerAction(a), rsF8, KEYBOARD);
    ClearSimButtonPressCheckers();
}

void CControllerConfigManager::InitialiseControllerActionNameArray() {
    // Assignment order TERAMATI, including the duplicate
    // PED_LOCK_TARGET and the untouched 28/53/58 slots.
    struct Name {
        e_ControllerAction action;
        const char* name;
    };
    static const Name names[] = {
        {PED_LOOKBEHIND, "PED_LOOKBEHIND"},
        {PED_CYCLE_WEAPON_LEFT, "PED_CYCLE_WEAPON_LEFT"},
        {PED_CYCLE_WEAPON_RIGHT, "PED_CYCLE_WEAPON_RIGHT"},
        {PED_LOCK_TARGET, "PED_LOCK_TARGET"},
        {PED_JUMPING, "PED_JUMPING"},
        {PED_SPRINT, "PED_SPRINT"},
        {PED_WALK, "SNEAK_ABOUT"},
        {PED_CYCLE_TARGET_LEFT, "PED_CYCLE_TARGET_LEFT"},
        {PED_CYCLE_TARGET_RIGHT, "PED_CYCLE_TARGET_RIGHT"},
        {PED_LOCK_TARGET, "PED_LOCK_TARGET"},
        {PED_CENTER_CAMERA_BEHIND_PLAYER, "PED_CENTER_CAMERA_BEHIND_PLAYER"},
        {VEHICLE_LOOKBEHIND, "VEHICLE_LOOKBEHIND"},
        {PED_DUCK, "PED_DUCK"},
        {PED_ANSWER_PHONE, "PED_ANSWER_PHONE"},
        {VEHICLE_STEER_LEFT, "VEHICLE_STEERLEFT"},
        {VEHICLE_STEER_RIGHT, "VEHICLE_STEERRIGHT"},
        {VEHICLE_STEER_UP, "VEHICLE_STEERUP"},
        {VEHICLE_STEER_DOWN, "VEHICLE_STEERDOWN"},
        {VEHICLE_LOOKLEFT, "VEHICLE_LOOKLEFT"},
        {VEHICLE_LOOKRIGHT, "VEHICLE_LOOKRIGHT"},
        {VEHICLE_MOUSELOOK, "VEHICLE_MOUSELOOK"},
        {VEHICLE_HORN, "VEHICLE_HORN"},
        {VEHICLE_HANDBRAKE, "VEHICLE_HANDBRAKE"},
        {VEHICLE_ACCELERATE, "VEHICLE_ACCELERATE"},
        {VEHICLE_BRAKE, "VEHICLE_BRAKE"},
        {VEHICLE_RADIO_STATION_UP, "VEHICLE_RADIO_STATION_UP"},
        {VEHICLE_RADIO_STATION_DOWN, "VEHICLE_RADIO_STATION_DOWN"},
        {TOGGLE_SUBMISSIONS, "TOGGLE_SUBMISSIONS"},
        {PED_SNIPER_ZOOM_IN, "PED_SNIPER_ZOOM_IN"},
        {PED_SNIPER_ZOOM_OUT, "PED_SNIPER_ZOOM_OUT"},
        {PED_1RST_PERSON_LOOK_LEFT, "PED_1RST_PERSON_LOOK_LEFT"},
        {PED_1RST_PERSON_LOOK_RIGHT, "PED_1RST_PERSON_LOOK_RIGHT"},
        {PED_1RST_PERSON_LOOK_UP, "PED_1RST_PERSON_LOOK_UP"},
        {PED_1RST_PERSON_LOOK_DOWN, "PED_1RST_PERSON_LOOK_DOWN"},
        {SHOW_MOUSE_POINTER_TOGGLE, "SHOW_MOUSE_POINTER_TOGGLE"},
        {CAMERA_CHANGE_VIEW_ALL_SITUATIONS,
         "CAMERA_CHANGE_VIEW_ALL_SITUATIONS"},
        {PED_FIREWEAPON, "PED_FIREWEAPON"},
        {PED_FIREWEAPON_ALT, "PED_FIREWEAPON_ALT"},
        {VEHICLE_FIREWEAPON, "VEHICLE_FIREWEAPON"},
        {VEHICLE_FIREWEAPON_ALT, "VEHICLE_FIREWEAPON_ALT"},
        {VEHICLE_ENTER_EXIT, "VEHICLE_ENTER_EXIT"},
        {CONVERSATION_NO, "CONVERSATION_NO"},
        {CONVERSATION_YES, "CONVERSATION_YES"},
        {GROUP_CONTROL_FWD, "GROUP_CONTROL_FWD"},
        {GROUP_CONTROL_BWD, "GROUP_CONTROL_BWD"},
        {GO_LEFT, "GO_LEFT"},
        {GO_RIGHT, "GO_RIGHT"},
        {GO_FORWARD, "GO_FORWARD"},
        {GO_BACK, "GO_BACK"},
        {VEHICLE_TURRETLEFT, "VEHICLE_TURRETLEFT"},
        {VEHICLE_TURRETRIGHT, "VEHICLE_TURRETRIGHT"},
        {VEHICLE_TURRETUP, "VEHICLE_TURRETUP"},
        {VEHICLE_TURRETDOWN, "VEHICLE_TURRETDOWN"},
        {NETWORK_TALK, "NETWORK_TALK"},
        {TOGGLE_DPAD, "TOGGLE_DPAD"},
        {SWITCH_DEBUG_CAM_ON, "SWITCH_DEBUG_CAM_ON"},
        {TAKE_SCREEN_SHOT, "TAKE_SCREEN_SHOT"},
    };
    GxtChar tmp[40];
    for (const Name& n : names) {
        AsciiToGxtChar(n.name, tmp);
        GxtStringCopy(m_arrControllerActionName[n.action], tmp, 40);
    }
    // Widget names are the enum names (TERAMATI string table
    // 0x82F9F0, actions 59..181).
    static const char* const widgetNames[] = {
        "widget_camera", "widget_ped_move", "widget_ped_move_left",
        "widget_ped_move_right", "widget_ped_move_up", "widget_ped_move_down",
        "widget_enter_car", "widget_brake", "widget_swipe_radio_up",
        "widget_swipe_radio_down", "widget_phone", "widget_gift",
        "widget_kiss", "widget_attack", "widget_swap_weapons",
        "widget_player_info", "widget_gang_follow", "widget_look_left",
        "widget_look_right", "widget_gang_recruit", "widget_gang_hold",
        "widget_reply_yes", "widget_reply_no", "widget_black_jack_hit",
        "widget_black_jack_stand", "widget_black_jack_double",
        "widget_black_jack_split", "widget_mission_start",
        "widget_mission_cancel", "widget_mission_start_vigilante",
        "widget_mission_cancel_vigilante", "widget_minigame_start",
        "widget_minigame_cancel", "widget_skip_cutscene",
        "widget_gambling_continue", "widget_gambling_quit",
        "widget_enter_targeting", "widget_zoom_in", "widget_zoom_out",
        "widget_crane_up", "widget_crane_down", "widget_helicopter_magnet_up",
        "widget_helicopter_magnet_down", "widget_vc_shoot", "widget_purchase",
        "widget_store_accept", "widget_store_cancel", "widget_store_back",
        "widget_store_buy", "widget_roulette_up", "widget_roulette_down",
        "widget_roulette_left", "widget_roulette_right", "widget_place_bet",
        "widget_remove_bet", "widget_button_dive", "widget_grab",
        "widget_vehicle_bomb", "widget_nitro", "widget_magnet",
        "widget_drop_item", "widget_drop_crane", "widget_race_left",
        "widget_race_right", "widget_vehicle_shoot_left",
        "widget_vehicle_shoot_right", "widget_vehicle_turret_left",
        "widget_vehicle_turret_right", "widget_horn", "widget_stinger",
        "widget_rocket", "widget_basketball_shoot", "widget_arcade_button",
        "widget_arcade_power_off", "widget_arcade_reset",
        "widget_arcade_joystick", "widget_train_next_station",
        "widget_tap_meter_button", "widget_handbrake",
        "widget_auto_hydraulics", "widget_radar", "widget_rhythm_exit",
        "widget_air_gun", "widget_school_left", "widget_school_right",
        "widget_hydraulics", "widget_gym_easier", "widget_gym_harder",
        "widget_school_continue", "widget_school_exit", "widget_itb_exit",
        "widget_video_poker_exit", "widget_vehicle_steer_left",
        "widget_vehicle_steer_right", "widget_explicit_bicycle",
        "widget_explicit_extinguisher", "widget_explicit_punch",
        "widget_explicit_throw", "widget_explicit_detonator",
        "widget_explicit_shoot", "widget_explicit_crouch",
        "widget_explicit_NVG", "widget_explicit_prev_weapon",
        "widget_explicit_next_weapon", "widget_explicit_look_back_keyboard",
        "widget_explicit_flight_ascend", "widget_explicit_flight_descend",
        "widget_explicit_flight_primary_attack",
        "widget_explicit_flight_secondary_attack",
        "widget_explicit_camera_zoom_in", "widget_explicit_camera_zoom_out",
        "widget_explicit_bunny_hop", "widget_explicit_accept",
        "widget_explicit_look_x", "widget_explicit_move_x",
        "widget_explicit_take_cover_left", "widget_explicit_take_cover_right",
        "widget_explicit_alt_attack", "widget_explicit_toggle_landing_gear",
        "widget_explicit_jump", "widget_accelerate", "widget_button_swim",
        "widget_sprint"};
    for (int i = 0; i < 123; i++) {
        AsciiToGxtChar(widgetNames[i], tmp);
        GxtStringCopy(m_arrControllerActionName[widget_camera + i], tmp, 40);
    }
}
