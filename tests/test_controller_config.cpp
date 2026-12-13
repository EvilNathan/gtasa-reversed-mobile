// Host tests for CControllerConfigManager
// (source/game/Core/ControllerConfig.cpp). External game systems are
// stubbed below with controllable state; only this class is exercised.
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_controller_config.cpp
//       source/game/Core/ControllerConfig.cpp -o /tmp/test_cc
#include "../source/game/Core/ControllerConfig.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- stub state -------------------------------------------------------------
static bool stub_keyDown[2048];
static bool stub_keyPressed[2048];
static int stub_getPadCalls = 0;
static CPad stub_pads[2];
static bool stub_padNull = false;
static char stub_ped[0x600];
static char stub_veh[0x10];
static bool stub_hasVeh = false, stub_hasPed = false;
static CMouseControllerState stub_mouseSetup;
static std::string stub_lastGxtKey;
static GxtChar stub_gxtText[64];
static bool stub_gxtNull = false;

alignas(16) char g_theText[0x100] asm("TheText");
alignas(16) char g_frontEnd[0x200] asm("FrontEndMenuManager");
alignas(16) char g_mobileMenu[0x40] asm("gMobileMenu");
alignas(16) char g_theCamera[0x2000] asm("TheCamera");
alignas(16) char g_joys[0x40] asm("AllValidWinJoys");
alignas(16) char g_mouseHelper[0x40] asm("MousePointerStateHelper");
char g_topLine[] asm("TopLineEmptyFile") = "THIS FILE IS NOT VALID YET";

// CPad statics + GetPad (Pad.cpp not linked).
CMouseControllerState CPad::PCTempMouseControllerState;
CMouseControllerState CPad::NewMouseControllerState;
CMouseControllerState CPad::OldMouseControllerState;
uint8 CPad::m_bMapPadOneToPadTwo;
CPad* CPad::GetPad(int32 pad) {
    stub_getPadCalls++;
    if (stub_padNull)
        return nullptr;
    return &stub_pads[pad & 1];
}

// Fake file layer: one in-memory file, handle 7.
static std::vector<uint8> fakeFile;
static size_t fakePos = 0;
void s_FileWrite(uint64, char* buf, int size) asm("_ZN8CFileMgr5WriteEyPci");
void s_FileWrite(uint64, char* buf, int size) {
    if (fakePos + size > fakeFile.size())
        fakeFile.resize(fakePos + size, 0);
    std::memcpy(fakeFile.data() + fakePos, buf, size);
    fakePos += size;
}
void s_FileReadBytes(uint64, char* buf, int size)
    asm("_ZN8CFileMgr9ReadBytesEyPci");
void s_FileReadBytes(uint64, char* buf, int size) {
    std::memset(buf, 0, size);
    size_t n = fakePos < fakeFile.size() ? fakeFile.size() - fakePos : 0;
    if (n > size_t(size))
        n = size;
    std::memcpy(buf, fakeFile.data() + fakePos, n);
    fakePos += size;
}
void s_FileSeek(uint64, int off, int whence) asm("_ZN8CFileMgr4SeekEyii");
void s_FileSeek(uint64, int off, int whence) {
    fakePos = whence == 0 ? size_t(off) : fakePos + off;
}
void s_OSFileRead(void*, void* buf, int size) asm("_Z11OS_FileReadPvS_i");
void s_OSFileRead(void*, void* buf, int size) {
    s_FileReadBytes(0, static_cast<char*>(buf), size);
}

int s_KeyboardPressed(int k) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
int s_KeyboardPressed(int k) { return stub_keyPressed[k & 2047]; }
int s_KeyboardIsDown(int k) asm("_Z18LIB_KeyboardIsDown13OSKeyboardKey");
int s_KeyboardIsDown(int k) { return stub_keyDown[k & 2047]; }
int s_RsKeyToOSWKey(int k) asm("_Z13RsKeyToOSWKey10RsKeyCodes");
int s_RsKeyToOSWKey(int k) { return k == 999 ? 100 : k; }
GxtChar* s_TextGet(void*, const char* key) asm("_ZN5CText3GetEPKc");
GxtChar* s_TextGet(void*, const char* key) {
    stub_lastGxtKey = key;
    if (stub_gxtNull)
        return nullptr;
    for (int i = 0; key[i] && i < 63; i++)
        stub_gxtText[i] = GxtChar(key[i]);
    stub_gxtText[std::strlen(key)] = 0;
    return stub_gxtText;
}
int s_GxtLen(GxtChar* s) asm("_ZN9CMessages18GetGxtStringLengthEPt");
int s_GxtLen(GxtChar* s) {
    int n = 0;
    while (s[n])
        n++;
    return n;
}
void s_GxtCopy(GxtChar* d, GxtChar* s, uint16 size)
    asm("_ZN9CMessages13GxtStringCopyEPtS0_t");
void s_GxtCopy(GxtChar* d, GxtChar* s, uint16 size) {
    int i = 0;
    while (i < size - 1 && s[i]) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
void s_Ascii(const char* s, GxtChar* d) asm("_Z14AsciiToGxtCharPKcPt");
void s_Ascii(const char* s, GxtChar* d) {
    int i = 0;
    while (s[i]) {
        d[i] = GxtChar(s[i]);
        i++;
    }
    d[i] = 0;
}
void s_Insert(GxtChar* src, int a, int, int, int, int, int, GxtChar* dst)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
void s_Insert(GxtChar* src, int a, int, int, int, int, int, GxtChar* dst) {
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i++] = GxtChar('0' + a % 10);
    dst[i] = 0;
}
void* s_FindVeh(int, bool) asm("_Z17FindPlayerVehicleib");
void* s_FindVeh(int, bool) { return stub_hasVeh ? stub_veh : nullptr; }
void* s_FindPed(int) asm("_Z13FindPlayerPedi");
void* s_FindPed(int) { return stub_hasPed ? stub_ped : nullptr; }
int16 s_FontCode(uint8 c) asm("_ZN5CFont14character_codeEh");
int16 s_FontCode(uint8 c) { return c == '?' ? 0 : c; }
CMouseControllerState s_MouseSetup(void*)
    asm("_ZN24CMousePointerStateHelper13GetMouseSetUpEv");
CMouseControllerState s_MouseSetup(void*) { return stub_mouseSetup; }

// ---- helpers ------------------------------------------------------------------
static CControllerConfigManager mgr;
static void resetAll() {
    std::memset(&mgr, 0, sizeof(mgr));
    std::memset(&ControlsManager, 0, sizeof(ControlsManager));
    std::memset(stub_pads, 0, sizeof(stub_pads));
    std::memset(g_frontEnd, 0, sizeof(g_frontEnd));
    std::memset(g_mobileMenu, 0, sizeof(g_mobileMenu));
    std::memset(g_theCamera, 0, sizeof(g_theCamera));
    std::memset(g_joys, 0, sizeof(g_joys));
    std::memset(stub_keyDown, 0, sizeof(stub_keyDown));
    std::memset(stub_keyPressed, 0, sizeof(stub_keyPressed));
    CPad::NewMouseControllerState = CMouseControllerState{};
    CPad::OldMouseControllerState = CMouseControllerState{};
    CPad::PCTempMouseControllerState = CMouseControllerState{};
    CPad::m_bMapPadOneToPadTwo = 0;
    stub_hasVeh = stub_hasPed = stub_padNull = stub_gxtNull = false;
    mgr.MakeControllerActionsBlank();
}
static std::string nameOf(e_ControllerAction a) {
    std::string s;
    for (int i = 0; i < 40 && mgr.m_arrControllerActionName[a][i]; i++)
        s += char(mgr.m_arrControllerActionName[a][i]);
    return s;
}

int main() {
    // Blank / set / count / order.
    resetAll();
    CHECK(mgr.GetControllerKeyAssociatedWithAction(PED_FIREWEAPON,
                                                   KEYBOARD) == rsNULL);
    CHECK(mgr.GetMouseButtonAssociatedWithAction(PED_FIREWEAPON) == 0);
    CHECK(mgr.GetNumOfSettingsForAction(PED_FIREWEAPON) == 0);
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 'A', KEYBOARD);
    CHECK(mgr.ConfigurationForAction[PED_FIREWEAPON][KEYBOARD].m_uiSetOrder ==
          FIRST);
    mgr.SetMouseButtonAssociatedWithAction(PED_FIREWEAPON, 1);
    CHECK(mgr.ConfigurationForAction[PED_FIREWEAPON][MOUSE].m_uiSetOrder ==
          SECOND);
    CHECK(mgr.GetNumOfSettingsForAction(PED_FIREWEAPON) == 2);
    // Re-setting a non-blank slot counts the old value: order grows.
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 'B', KEYBOARD);
    CHECK(mgr.ConfigurationForAction[PED_FIREWEAPON][KEYBOARD].m_uiSetOrder ==
          THIRD);
    mgr.ClearSettingsAssociatedWithAction(PED_FIREWEAPON, KEYBOARD);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(PED_FIREWEAPON,
                                                   KEYBOARD) == rsNULL);
    CHECK(mgr.ConfigurationForAction[PED_FIREWEAPON][MOUSE].m_uiSetOrder ==
          FIRST); // ResetSettingOrder compacted 2 -> 1

    // Joy just up/down + button state.
    resetAll();
    mgr.m_OldJoyState = (1 << 2) | (1 << 5);
    mgr.m_NewJoyState = (1 << 5) | (1 << 7);
    CHECK(mgr.GetJoyButtonJustUp() == JOYBUTTON_THREE);
    CHECK(mgr.GetJoyButtonJustDown() == JOYBUTTON_EIGHT);
    mgr.UpdateJoyButtonState(1);
    CHECK(mgr.m_arrJoyButtonState[1][5] && mgr.m_arrJoyButtonState[1][7] &&
          !mgr.m_arrJoyButtonState[1][2]);
    mgr.m_bStickL_X_Rgh_Lft_MovementBothDown[0] = true;
    mgr.MouseFoundInitSet = true;
    mgr.ClearSimButtonPressCheckers();
    CHECK(!mgr.m_bStickL_X_Rgh_Lft_MovementBothDown[0]);
    CHECK(mgr.MouseFoundInitSet); // not cleared (quirk)

    // Mouse store/getters, mapping 2->middle byte, 3->right byte.
    resetAll();
    mgr.StoreMouseButtonState(MIDDLE_MS_BUTTON, true);
    CHECK(CPad::PCTempMouseControllerState.m_bMiddleButton == 1);
    mgr.StoreMouseButtonState(eMouseButtons(9), true); // no-op
    CPad::NewMouseControllerState.m_bRightButton = 1;
    CPad::OldMouseControllerState.m_bLeftButton = 1;
    CHECK(mgr.GetIsMouseButtonDown(RsKeyCodes(3)));
    CHECK(!mgr.GetIsMouseButtonDown(RsKeyCodes(1)));
    CHECK(mgr.GetIsMouseButtonUp(RsKeyCodes(1)));
    CHECK(!mgr.GetIsMouseButtonUp(RsKeyCodes(0))); // invalid -> false
    CHECK(mgr.GetIsMouseButtonJustUp(RsKeyCodes(1)));
    CHECK(!mgr.GetIsMouseButtonJustUp(RsKeyCodes(3)));

    // Keyboard getters.
    stub_keyDown[int('A')] = true;
    stub_keyPressed[int('B')] = true;
    CHECK(mgr.GetIsKeyboardKeyDown(RsKeyCodes('A')));
    CHECK(!mgr.GetIsKeyboardKeyDown(RsKeyCodes(999))); // OS sentinel 100
    CHECK(mgr.GetIsKeyboardKeyJustDown(RsKeyCodes('B')));

    // Action type / combo.
    CHECK(mgr.GetActionType(PED_FIREWEAPON) == FIRST_THIRD_PERSON);
    CHECK(mgr.GetActionType(VEHICLE_ENTER_EXIT) == IN_CAR_THIRD_PERSON);
    CHECK(mgr.GetActionType(NUM_OF_1STPERSON_ACTIONS) == NO_ACTION_TYPE);
    CHECK(mgr.GetActionType(widget_sprint) == NO_ACTION_TYPE);
    CHECK(!mgr.GetIsActionAButtonCombo(VEHICLE_LOOKBEHIND));
    CHECK(mgr.GetButtonComboText(VEHICLE_LOOKBEHIND) != nullptr);
    CHECK(stub_lastGxtKey == "FEC_LBC");
    CHECK(mgr.GetButtonComboText(PED_FIREWEAPON) == nullptr);

    // Text getters.
    resetAll();
    CHECK(mgr.GetControllerSettingTextKeyBoard(PED_FIREWEAPON, KEYBOARD) ==
          nullptr);
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, rsF5, KEYBOARD);
    GxtChar* t = mgr.GetControllerSettingTextKeyBoard(PED_FIREWEAPON,
                                                      KEYBOARD);
    CHECK(t && t[0] == 'F' && stub_lastGxtKey == "FEC_FNC");
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, ' ', KEYBOARD);
    mgr.GetControllerSettingTextKeyBoard(PED_FIREWEAPON, KEYBOARD);
    CHECK(stub_lastGxtKey == "FEC_SPC");
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, '?', KEYBOARD);
    t = mgr.GetControllerSettingTextKeyBoard(PED_FIREWEAPON, KEYBOARD);
    CHECK(t && t[0] == '#' && t[1] == 0); // character_code 0 -> '#'
    mgr.SetMouseButtonAssociatedWithAction(PED_FIREWEAPON, 4);
    mgr.GetControllerSettingTextMouse(PED_FIREWEAPON);
    CHECK(stub_lastGxtKey == "FEC_MWF");
    CHECK(mgr.GetControllerSettingTextJoystick(PED_FIREWEAPON) == nullptr);
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 3, JOY_STICK);
    t = mgr.GetControllerSettingTextJoystick(PED_FIREWEAPON);
    CHECK(t && stub_lastGxtKey == "FEC_JBO");
    CHECK(mgr.GetFirstKeyboardControllerText(PED_FIREWEAPON) != nullptr);
    CHECK(mgr.GetControllerSettingTextWithOrderNumber(PED_FIREWEAPON,
                                                      FIRST) != nullptr);

    // GetGxtStringOfCommandKeys: mouse first when FrontEnd byte 0.
    resetAll();
    mgr.SetMouseButtonAssociatedWithAction(PED_FIREWEAPON, 1);
    GxtChar out[32];
    mgr.GetGxtStringOfCommandKeys(PED_FIREWEAPON, out, 32);
    CHECK(out[0] == 'F' && stub_lastGxtKey == "FEC_MSL");
    mgr.GetGxtStringOfCommandKeys(PED_FIREWEAPON, out, 8); // len 7 + 1
    CHECK(out[0] == 0); // remaining <= 1
    resetAll();
    mgr.GetGxtStringOfCommandKeys(PED_FIREWEAPON, out, 8);
    CHECK(out[0] == 0 && out[6] == 0); // null text zero-fill

    // Init mouse / joypad / default.
    resetAll();
    CMouseControllerState ms{};
    ms.m_bLeftButton = ms.m_bWheelMovedUp = 1;
    mgr.InitDefaultControlConfigMouse(ms, true);
    CHECK(mgr.MouseFoundInitSet);
    CHECK(mgr.GetMouseButtonAssociatedWithAction(PED_FIREWEAPON) == 1);
    CHECK(mgr.GetMouseButtonAssociatedWithAction(PED_CYCLE_WEAPON_LEFT) == 4);
    CHECK(mgr.GetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_OUT) == 5);
    resetAll();
    mgr.InitDefaultControlConfigJoyPad(0x20); // clamps to 16
    CHECK(mgr.m_bJoyJustInitialised);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(CONVERSATION_NO,
                                                   JOY_STICK) == 16);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(VEHICLE_ENTER_EXIT,
                                                   JOY_STICK) == 4);
    resetAll();
    mgr.InitDefaultControlConfigJoyPad(1);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(PED_FIREWEAPON,
                                                   JOY_STICK) == 1);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(CONVERSATION_NO,
                                                   JOY_STICK) == 0);
    resetAll();
    mgr.InitDefaultControlConfiguration();
    CHECK(mgr.GetControllerKeyAssociatedWithAction(GO_FORWARD, KEYBOARD) ==
          rsUP);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(GO_FORWARD,
                                                   OPTIONAL_EXTRA_KEY) == 'W');
    CHECK(mgr.GetControllerKeyAssociatedWithAction(widget_sprint, KEYBOARD) ==
          rsF8);
    *reinterpret_cast<int32*>(g_frontEnd + 0x44) = 1;
    resetAll();
    *reinterpret_cast<int32*>(g_frontEnd + 0x44) = 1;
    mgr.InitDefaultControlConfiguration();
    CHECK(mgr.GetControllerKeyAssociatedWithAction(GO_FORWARD,
                                                   OPTIONAL_EXTRA_KEY) == 'Z');
    CHECK(mgr.GetControllerKeyAssociatedWithAction(VEHICLE_STEER_LEFT,
                                                   KEYBOARD) == 'Q');

    // Action names.
    resetAll();
    mgr.m_arrControllerActionName[VEHICLE_RADIO_TRACK_SKIP][0] = 'X';
    mgr.InitialiseControllerActionNameArray();
    CHECK(nameOf(PED_WALK) == "SNEAK_ABOUT");
    CHECK(nameOf(PED_LOCK_TARGET) == "PED_LOCK_TARGET");
    CHECK(nameOf(VEHICLE_RADIO_TRACK_SKIP) == "X"); // untouched
    CHECK(nameOf(widget_camera) == "widget_camera");
    CHECK(nameOf(widget_sprint) == "widget_sprint");

    // Affect ButtonDown/Up, driving and on foot.
    resetAll();
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 'A', KEYBOARD);
    mgr.SetControllerKeyAssociatedWithAction(NETWORK_TALK, 'T', KEYBOARD);
    mgr.AffectControllerStateOn_ButtonDown('A', KEYBOARD);
    CHECK(stub_pads[0].PCTempKeyState.ButtonCircle == 255);
    mgr.AffectControllerStateOn_ButtonDown('T', KEYBOARD);
    CHECK(stub_pads[0].PCTempKeyState.m_bChatIndicated == 255);
    mgr.AffectControllerStateOn_ButtonUp('T', KEYBOARD);
    CHECK(stub_pads[0].PCTempKeyState.m_bChatIndicated == 0);
    mgr.AffectControllerStateOn_ButtonDown(rsNULL, KEYBOARD); // blank: no-op
    stub_hasVeh = stub_hasPed = true;
    *reinterpret_cast<int32*>(stub_ped + 0x54C) = 50;
    mgr.SetControllerKeyAssociatedWithAction(VEHICLE_ACCELERATE, 'W',
                                             KEYBOARD);
    mgr.AffectControllerStateOn_ButtonDown('W', KEYBOARD);
    CHECK(stub_pads[0].PCTempKeyState.ButtonCross == 255);
    // Stick both-down quirk: flag already set -> axis 0, stays set.
    CControllerState s{};
    mgr.m_bStickL_X_Rgh_Lft_MovementBothDown[KEYBOARD] = true;
    mgr.SetControllerKeyAssociatedWithAction(GO_LEFT, 'L', KEYBOARD);
    mgr.AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnly(
        'L', KEYBOARD, s);
    CHECK(s.LeftStickX == 0);

    // AffectPadFromKeyBoard / Mouse quirks.
    resetAll();
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 'A', KEYBOARD);
    stub_keyDown[int('A')] = true;
    mgr.AffectPadFromKeyBoard();
    CHECK(stub_pads[0].PCTempKeyState.ButtonCircle == 255);
    resetAll();
    mgr.SetMouseButtonAssociatedWithAction(NETWORK_TALK, 1);
    stub_pads[0].PCTempMouseState.m_bChatIndicated = 255;
    mgr.AffectPadFromMouse(); // button up -> clears, no ButtonDown
    CHECK(stub_pads[0].PCTempMouseState.m_bChatIndicated == 0);

    // UpdateJoyInConfigMenus, normal + special face rotation.
    resetAll();
    mgr.UpdateJoyInConfigMenus_ButtonDown(1, 0);
    CHECK(stub_pads[0].PCTempJoyState.ButtonCircle == 255);
    mgr.UpdateJoyInConfigMenus_ButtonDown(12, 0); // Start only on pad 1
    CHECK(stub_pads[0].PCTempJoyState.Start == 0);
    mgr.UpdateJoyInConfigMenus_ButtonUp(1, 0);
    CHECK(stub_pads[0].PCTempJoyState.ButtonCircle == 0);
    *reinterpret_cast<int32*>(g_joys + 8) = 0x3427;
    *reinterpret_cast<int32*>(g_joys + 0xC) = 0x1190;
    mgr.UpdateJoyInConfigMenus_ButtonDown(1, 0);
    CHECK(stub_pads[0].PCTempJoyState.ButtonTriangle == 255);

    // DeleteMatching dispatch.
    resetAll();
    mgr.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 'A', KEYBOARD);
    mgr.SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, 'A',
                                             KEYBOARD);
    mgr.SetControllerKeyAssociatedWithAction(CAMERA_CHANGE_VIEW_ALL_SITUATIONS,
                                             'A', KEYBOARD);
    mgr.DeleteMatchingActionInitiators(PED_FIREWEAPON, 'A', KEYBOARD);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(PED_FIREWEAPON,
                                                   KEYBOARD) == rsNULL);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(
              CAMERA_CHANGE_VIEW_ALL_SITUATIONS, KEYBOARD) == rsNULL);
    CHECK(mgr.GetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON,
                                                   KEYBOARD) == 'A');

    // Save/Load round-trip on the global instance.
    resetAll();
    ControlsManager.MakeControllerActionsBlank();
    ControlsManager.SetControllerKeyAssociatedWithAction(PED_FIREWEAPON, 'A',
                                                         KEYBOARD);
    fakeFile.assign(4, 0);
    *reinterpret_cast<int32*>(fakeFile.data()) = 8; // version
    fakePos = 4;
    mgr.SaveSettings(7); // `this` ignored, writes ControlsManager
    ControlsManager.MakeControllerActionsBlank();
    fakePos = 0;
    CHECK(mgr.LoadSettings(7));
    CHECK(ControlsManager.GetControllerKeyAssociatedWithAction(
              PED_FIREWEAPON, KEYBOARD) == 'A');
    CHECK(mgr.LoadSettings(0)); // file 0 -> true
    fakeFile.assign(29, 0);
    std::memcpy(fakeFile.data(), "THIS FILE IS NOT VALID YET", 26);
    fakePos = 0;
    CHECK(mgr.LoadSettings(7)); // empty-file marker -> true
    fakeFile.assign(64, 0);
    *reinterpret_cast<int32*>(fakeFile.data()) = 8;
    *reinterpret_cast<int32*>(fakeFile.data() + 4) = 99; // bad index
    fakePos = 0;
    CHECK(!mgr.LoadSettings(7));

    // ReinitControls uses the global + mouse setup stub.
    resetAll();
    stub_mouseSetup = CMouseControllerState{};
    stub_mouseSetup.m_bLeftButton = 1;
    mgr.ReinitControls();
    CHECK(ControlsManager.GetControllerKeyAssociatedWithAction(
              GO_FORWARD, KEYBOARD) == rsUP);
    CHECK(ControlsManager.GetMouseButtonAssociatedWithAction(
              PED_FIREWEAPON) == 1);

    std::printf(failures ? "%d FAILURES\n" : "ALL OK\n", failures);
    return failures ? 1 : 0;
}
