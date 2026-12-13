#pragma once

#include "../../core/Types.h"
#include "Pad.h" // CControllerState, CMouseControllerState

// CControllerConfigManager — Core/ControllerConfig.cpp in the original
// (DWARF controllerconfig.h:363, byte_size 0x4FE4, no vtable: first
// member at offset 0). All 57 ledger symbols reimplemented in
// ControllerConfig.cpp from the arm64 disassembly at
// 0x4C241C..0x4C9DFC (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
//
// Layout, enum values and signatures are DWARF of the locked build
// (TERAMATI). The constructor is only inlined in the original (no
// ledger symbol); ClearUniquePcButtons / LoadUserControlConfiguration
// / SaveUserControlConfiguration are declared in DWARF but have no
// symbol in the locked build, so they are not declared here.

using GxtChar = uint16; // same alias as Stats.h

// DWARF controllerconfig.h:76. 182 real actions + NUM sentinel;
// ConfigurationForAction / m_arrControllerActionName are sized 182.
enum e_ControllerAction {
    PED_FIREWEAPON = 0,
    PED_FIREWEAPON_ALT = 1,
    PED_CYCLE_WEAPON_RIGHT = 2,
    PED_CYCLE_WEAPON_LEFT = 3,
    GO_FORWARD = 4,
    GO_BACK = 5,
    GO_LEFT = 6,
    GO_RIGHT = 7,
    PED_SNIPER_ZOOM_IN = 8,
    PED_SNIPER_ZOOM_OUT = 9,
    VEHICLE_ENTER_EXIT = 10,
    CAMERA_CHANGE_VIEW_ALL_SITUATIONS = 11,
    PED_JUMPING = 12,
    PED_SPRINT = 13,
    PED_LOOKBEHIND = 14,
    PED_DUCK = 15,
    PED_ANSWER_PHONE = 16,
    PED_WALK = 17,
    VEHICLE_FIREWEAPON = 18,
    VEHICLE_FIREWEAPON_ALT = 19,
    VEHICLE_STEER_LEFT = 20,
    VEHICLE_STEER_RIGHT = 21,
    VEHICLE_STEER_UP = 22,
    VEHICLE_STEER_DOWN = 23,
    VEHICLE_ACCELERATE = 24,
    VEHICLE_BRAKE = 25,
    VEHICLE_RADIO_STATION_UP = 26,
    VEHICLE_RADIO_STATION_DOWN = 27,
    VEHICLE_RADIO_TRACK_SKIP = 28,
    VEHICLE_HORN = 29,
    TOGGLE_SUBMISSIONS = 30,
    VEHICLE_HANDBRAKE = 31,
    PED_1RST_PERSON_LOOK_LEFT = 32,
    PED_1RST_PERSON_LOOK_RIGHT = 33,
    VEHICLE_LOOKLEFT = 34,
    VEHICLE_LOOKRIGHT = 35,
    VEHICLE_LOOKBEHIND = 36,
    VEHICLE_MOUSELOOK = 37,
    VEHICLE_TURRETLEFT = 38,
    VEHICLE_TURRETRIGHT = 39,
    VEHICLE_TURRETUP = 40,
    VEHICLE_TURRETDOWN = 41,
    PED_CYCLE_TARGET_LEFT = 42,
    PED_CYCLE_TARGET_RIGHT = 43,
    PED_CENTER_CAMERA_BEHIND_PLAYER = 44,
    PED_LOCK_TARGET = 45,
    NETWORK_TALK = 46,
    CONVERSATION_YES = 47,
    CONVERSATION_NO = 48,
    GROUP_CONTROL_FWD = 49,
    GROUP_CONTROL_BWD = 50,
    PED_1RST_PERSON_LOOK_UP = 51,
    PED_1RST_PERSON_LOOK_DOWN = 52,
    NUM_OF_1STPERSON_ACTIONS = 53,
    TOGGLE_DPAD = 54,
    SWITCH_DEBUG_CAM_ON = 55,
    TAKE_SCREEN_SHOT = 56,
    SHOW_MOUSE_POINTER_TOGGLE = 57,
    SWITCH_CAM_DEBUG_MENU = 58,
    widget_camera = 59,
    widget_ped_move = 60,
    widget_ped_move_left = 61,
    widget_ped_move_right = 62,
    widget_ped_move_up = 63,
    widget_ped_move_down = 64,
    widget_enter_car = 65,
    widget_brake = 66,
    widget_swipe_radio_up = 67,
    widget_swipe_radio_down = 68,
    widget_phone = 69,
    widget_gift = 70,
    widget_kiss = 71,
    widget_attack = 72,
    widget_swap_weapons = 73,
    widget_player_info = 74,
    widget_gang_follow = 75,
    widget_look_left = 76,
    widget_look_right = 77,
    widget_gang_recruit = 78,
    widget_gang_hold = 79,
    widget_reply_yes = 80,
    widget_reply_no = 81,
    widget_black_jack_hit = 82,
    widget_black_jack_stand = 83,
    widget_black_jack_double = 84,
    widget_black_jack_split = 85,
    widget_mission_start = 86,
    widget_mission_cancel = 87,
    widget_mission_start_vigilante = 88,
    widget_mission_cancel_vigilante = 89,
    widget_minigame_start = 90,
    widget_minigame_cancel = 91,
    widget_skip_cutscene = 92,
    widget_gambling_continue = 93,
    widget_gambling_quit = 94,
    widget_enter_targeting = 95,
    widget_zoom_in = 96,
    widget_zoom_out = 97,
    widget_crane_up = 98,
    widget_crane_down = 99,
    widget_helicopter_magnet_up = 100,
    widget_helicopter_magnet_down = 101,
    widget_vc_shoot = 102,
    widget_purchase = 103,
    widget_store_accept = 104,
    widget_store_cancel = 105,
    widget_store_back = 106,
    widget_store_buy = 107,
    widget_roulette_up = 108,
    widget_roulette_down = 109,
    widget_roulette_left = 110,
    widget_roulette_right = 111,
    widget_place_bet = 112,
    widget_remove_bet = 113,
    widget_button_dive = 114,
    widget_grab = 115,
    widget_vehicle_bomb = 116,
    widget_nitro = 117,
    widget_magnet = 118,
    widget_drop_item = 119,
    widget_drop_crane = 120,
    widget_race_left = 121,
    widget_race_right = 122,
    widget_vehicle_shoot_left = 123,
    widget_vehicle_shoot_right = 124,
    widget_vehicle_turret_left = 125,
    widget_vehicle_turret_right = 126,
    widget_horn = 127,
    widget_stinger = 128,
    widget_rocket = 129,
    widget_basketball_shoot = 130,
    widget_arcade_button = 131,
    widget_arcade_power_off = 132,
    widget_arcade_reset = 133,
    widget_arcade_joystick = 134,
    widget_train_next_station = 135,
    widget_tap_meter_button = 136,
    widget_handbrake = 137,
    widget_auto_hydraulics = 138,
    widget_radar = 139,
    widget_rhythm_exit = 140,
    widget_air_gun = 141,
    widget_school_left = 142,
    widget_school_right = 143,
    widget_hydraulics = 144,
    widget_gym_easier = 145,
    widget_gym_harder = 146,
    widget_school_continue = 147,
    widget_school_exit = 148,
    widget_itb_exit = 149,
    widget_video_poker_exit = 150,
    widget_vehicle_steer_left = 151,
    widget_vehicle_steer_right = 152,
    widget_explicit_bicycle = 153,
    widget_explicit_extinguisher = 154,
    widget_explicit_punch = 155,
    widget_explicit_throw = 156,
    widget_explicit_detonator = 157,
    widget_explicit_shoot = 158,
    widget_explicit_crouch = 159,
    widget_explicit_NVG = 160,
    widget_explicit_prev_weapon = 161,
    widget_explicit_next_weapon = 162,
    widget_explicit_look_back_keyboard = 163,
    widget_explicit_flight_ascend = 164,
    widget_explicit_flight_descend = 165,
    widget_explicit_flight_primary_attack = 166,
    widget_explicit_flight_secondary_attack = 167,
    widget_explicit_camera_zoom_in = 168,
    widget_explicit_camera_zoom_out = 169,
    widget_explicit_bunny_hop = 170,
    widget_explicit_accept = 171,
    widget_explicit_look_x = 172,
    widget_explicit_move_x = 173,
    widget_explicit_take_cover_left = 174,
    widget_explicit_take_cover_right = 175,
    widget_explicit_alt_attack = 176,
    widget_explicit_toggle_landing_gear = 177,
    widget_explicit_jump = 178,
    widget_accelerate = 179,
    widget_button_swim = 180,
    widget_sprint = 181,
    NUM_OF_CONTROLLER_ACTIONS = 182,
};

// DWARF controllerconfig.h:312.
enum eMouseButtons {
    NO_BUTTON = 0,
    LEFT_MS_BUTTON = 1,
    MIDDLE_MS_BUTTON = 2,
    RIGHT_MS_BUTTON = 3,
    WHEEL_MS_UP = 4,
    WHEEL_MS_DOWN = 5,
    FIRST_MS_X_BUTTON = 6,
    SECOND_MS_X_BUTTON = 7,
};

// DWARF controllerconfig.h:319. Index into ConfigurationForAction[a][.].
enum eControllerType {
    KEYBOARD = 0,
    OPTIONAL_EXTRA_KEY = 1,
    MOUSE = 2,
    JOY_STICK = 3,
};

// DWARF controllerconfig.h:323.
enum eContSetOrder {
    NO_ORDER_SET = 0,
    FIRST = 1,
    SECOND = 2,
    THIRD = 3,
    FOURTH = 4,
};

// DWARF controllerconfig.h:328.
enum eJOY_BUTTONS {
    NO_JOYBUTTONS = 0,
    JOYBUTTON_ONE = 1,
    JOYBUTTON_TWO = 2,
    JOYBUTTON_THREE = 3,
    JOYBUTTON_FOUR = 4,
    JOYBUTTON_FIVE = 5,
    JOYBUTTON_SIX = 6,
    JOYBUTTON_SEVEN = 7,
    JOYBUTTON_EIGHT = 8,
    JOYBUTTON_NINE = 9,
    JOYBUTTON_TEN = 10,
    JOYBUTTON_ELEVEN = 11,
    JOYBUTTON_TWELVE = 12,
    JOYBUTTON_THIRTEEN = 13,
    JOYBUTTON_FOURTEEN = 14,
    JOYBUTTON_FIFTHTEEN = 15,
    JOYBUTTON_SIXTEEN = 16,
};

// DWARF controllerconfig.h:336.
enum eACTION_TYPE {
    FIRST_PERSON = 0,
    THIRD_PERSON = 1,
    IN_CAR = 2,
    IN_CAR_THIRD_PERSON = 3,
    COMMON_CONTROLS = 4,
    FIRST_THIRD_PERSON = 5,
    NO_ACTION_TYPE = 6,
};

// DWARF skeleton/skeleton.h:182. Plain ASCII codes (< 1000) are also
// stored in ConfigurationForAction; rsNULL (1056 = 0x420) is the
// blank value for the two keyboard slots (TERAMATI 0x4C241C).
enum RsKeyCodes {
    rsESC = 1000,
    rsF1 = 1001,
    rsF2 = 1002,
    rsF3 = 1003,
    rsF4 = 1004,
    rsF5 = 1005,
    rsF6 = 1006,
    rsF7 = 1007,
    rsF8 = 1008,
    rsF9 = 1009,
    rsF10 = 1010,
    rsF11 = 1011,
    rsF12 = 1012,
    rsINS = 1013,
    rsDEL = 1014,
    rsHOME = 1015,
    rsEND = 1016,
    rsPGUP = 1017,
    rsPGDN = 1018,
    rsUP = 1019,
    rsDOWN = 1020,
    rsLEFT = 1021,
    rsRIGHT = 1022,
    rsNUMPAD_FRW_SLASH = 1023,
    rsNUMPAD_STAR = 1024,
    rsNUMPAD_PLUS_SIGN = 1025,
    rsNUMPAD_MINUS = 1026,
    rsNUMPAD_DOT = 1027,
    rsNUMPAD_ONE = 1028,
    rsNUMPAD_TWO = 1029,
    rsNUMPAD_THREE = 1030,
    rsNUMPAD_FOUR = 1031,
    rsNUMPAD_FIVE = 1032,
    rsNUMLOCK = 1033,
    rsNUMPAD_SIX = 1034,
    rsNUMPAD_SEVEN = 1035,
    rsNUMPAD_EIGHT = 1036,
    rsNUMPAD_NINE = 1037,
    rsNUMPAD_ZERO = 1038,
    rsNUMPAD_ENTER = 1039,
    rsSCROLL_LOCK = 1040,
    rsPAUSE_BREAK = 1041,
    rsBACKSP = 1042,
    rsTAB = 1043,
    rsCAPSLK = 1044,
    rsENTER = 1045,
    rsLSHIFT = 1046,
    rsRSHIFT = 1047,
    rsSHIFT = 1048,
    rsLCTRL = 1049,
    rsRCTRL = 1050,
    rsLALT = 1051,
    rsRALT = 1052,
    rsLEFT_WINDOW_KEY = 1053,
    rsRIGHT_WINDOW_KEY = 1054,
    rsRIGHT_CLICK_MENU = 1055,
    rsNULL = 1056,
};

// DWARF controllerconfig.h:341, byte_size 8.
class CControllerConfig {
public:
    uint32 m_uiActionInitiator; // 0x00
    eContSetOrder m_uiSetOrder; // 0x04
};

VALIDATE_SIZE(CControllerConfig, 0x8);
VALIDATE_OFFSET(CControllerConfig, m_uiActionInitiator, 0x00);
VALIDATE_OFFSET(CControllerConfig, m_uiSetOrder, 0x04);

class CControllerConfigManager {
public:
    bool m_bJoyJustInitialised; // 0x0000
    // 0x0001..0x0003 padding
    int32 m_OldJoyState;       // 0x0004 (button bitmask, TERAMATI)
    int32 m_NewJoyState;       // 0x0008
    GxtChar m_arrControllerActionName[182][40]; // 0x000C
    bool m_arrJoyButtonState[2][17];            // 0x38EC
    // 0x390E..0x390F padding (2 bytes)
    CControllerConfig ConfigurationForAction[182][4]; // 0x3910
    bool m_bStickL_X_Rgh_Lft_MovementBothDown[4]; // 0x4FD0
    bool m_bStickL_Up_Dwn_MovementBothDown[4];    // 0x4FD4
    bool m_bStickR_X_Rgh_Lft_MovementBothDown[4]; // 0x4FD8
    bool m_bStickR_Up_Dwn_MovementBothDown[4];    // 0x4FDC
    bool MouseFoundInitSet;                       // 0x4FE0
    // 0x4FE1..0x4FE3 padding to byte_size 0x4FE4

    eJOY_BUTTONS GetJoyButtonJustUp();   // 0x4C2524
    eJOY_BUTTONS GetJoyButtonJustDown(); // 0x4C2670
    void InitDefaultControlConfiguration(); // 0x4C3EF0
    void InitDefaultControlConfigMouse(const CMouseControllerState& state,
                                       bool setOrder); // 0x4C5940
    void InitDefaultControlConfigJoyPad(uint32 buttons); // 0x4C2BCC
    void InitialiseControllerActionNameArray();          // 0x4C5D6C
    void StoreMouseButtonState(eMouseButtons button, bool down); // 0x4C6514
    void UpdateJoyInConfigMenus_ButtonDown(int32 button, int pad); // 0x4C65A8
    void AffectControllerStateOn_ButtonDown(int32 key,
                                            eControllerType type); // 0x4C6720
    void AffectControllerStateOn_ButtonDown_Driving(
        int32 key, eControllerType type, CControllerState& state); // 0x4C6A5C
    void AffectControllerStateOn_ButtonDown_FirstPersonOnly(
        int32 key, eControllerType type, CControllerState& state); // 0x4C70B8
    void AffectControllerStateOn_ButtonDown_ThirdPersonOnly(
        int32 key, eControllerType type, CControllerState& state); // 0x4C7104
    void AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnly(
        int32 key, eControllerType type, CControllerState& state); // 0x4C6DBC
    void AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnly(
        int32 key, eControllerType type, CControllerState& state); // 0x4C6DA0
    void AffectControllerStateOn_ButtonDown_DebugStuff(
        int32 key, eControllerType type); // 0x4C7270 (empty)
    void AffectControllerStateOn_ButtonDown_AllStates(
        int32 key, eControllerType type, CControllerState& state); // 0x4C71D4
    void ClearSimButtonPressCheckers(); // 0x4C7A14
    GxtChar* GetFirstKeyboardControllerText(e_ControllerAction action); // 0x4C9A90
    eACTION_TYPE GetActionType(e_ControllerAction action); // 0x4C91B8
    void UpdateJoyInConfigMenus_ButtonUp(int32 button, int pad); // 0x4C7274
    void AffectControllerStateOn_ButtonUp(int32 key,
                                          eControllerType type); // 0x4C73AC
    void AffectControllerStateOn_ButtonUp_All_Player_States(
        int32 key, eControllerType type, CControllerState& state); // 0x4C74C4
    void AffectControllerStateOn_ButtonUp_DebugStuff(
        int32 key, eControllerType type); // 0x4C74F4 (empty)
    void ClearSettingsAssociatedWithAction(e_ControllerAction action,
                                           eControllerType type); // 0x4C24F8
    void MakeControllerActionsBlank(); // 0x4C241C
    void ReinitControls();             // 0x4C3E98
    bool GetIsActionAButtonCombo(e_ControllerAction action); // 0x4C9DC4
    GxtChar* GetButtonComboText(e_ControllerAction action);  // 0x4C9DCC
    GxtChar* GetControllerSettingTextKeyBoard(e_ControllerAction action,
                                              eControllerType type); // 0x4C9474
    GxtChar* GetControllerSettingTextMouse(e_ControllerAction action); // 0x4C99E0
    GxtChar* GetControllerSettingTextJoystick(e_ControllerAction action); // 0x4C9A18
    void UpdateJoyButtonState(int buttons); // 0x4C9C98
    uint32 GetNumOfSettingsForAction(e_ControllerAction action); // 0x4C9AF0
    void GetGxtStringOfCommandKeys(uint16 command, GxtChar* out,
                                   uint16 length); // 0x4C9B34
    GxtChar* GetControllerSettingTextWithOrderNumber(
        e_ControllerAction action, eContSetOrder order); // 0x4C937C
    void SetControllerKeyAssociatedWithAction(e_ControllerAction action,
                                              int32 key,
                                              eControllerType type); // 0x4C5C94
    int32 GetControllerKeyAssociatedWithAction(e_ControllerAction action,
                                               eControllerType type); // 0x4C725C
    void SetMouseButtonAssociatedWithAction(e_ControllerAction action,
                                            int32 button); // 0x4C5D1C
    int32 GetMouseButtonAssociatedWithAction(e_ControllerAction action); // 0x4C9DF0
    void DeleteMatchingActionInitiators(e_ControllerAction action, int32 key,
                                        eControllerType type); // 0x4C8D74
    void AffectPadFromKeyBoard(); // 0x4C74F8
    void AffectPadFromMouse();    // 0x4C7704
    bool GetIsKeyboardKeyDown(RsKeyCodes key);       // 0x4C76CC
    bool GetIsMouseButtonJustUp(RsKeyCodes button);  // 0x4C7A58
    bool GetIsMouseButtonDown(RsKeyCodes button);    // 0x4C77B4
    bool GetIsMouseButtonUp(RsKeyCodes button);      // 0x4C78E4
    void ResetSettingOrder(e_ControllerAction action); // 0x4C91D8
    void SaveSettings(int file); // 0x4C27BC
    bool LoadSettings(int file); // 0x4C28FC
    bool GetIsKeyboardKeyJustDown(RsKeyCodes key); // 0x4C7A20

protected:
    void DeleteMatchingCommonControls(e_ControllerAction action, int32 key,
                                      eControllerType type); // 0x4C7C30
    void DeleteMatching3rdPersonControls(e_ControllerAction action, int32 key,
                                         eControllerType type); // 0x4C7E78
    void DeleteMatchingVehicleControls(e_ControllerAction action, int32 key,
                                       eControllerType type); // 0x4C8604
    void DeleteMatchingVehicle_3rdPersonControls(e_ControllerAction action,
                                                 int32 key,
                                                 eControllerType type); // 0x4C8C20
    void DeleteMatching1rstPersonControls(e_ControllerAction action, int32 key,
                                          eControllerType type); // 0x4C8C8C
    void DeleteMatching1rst3rdPersonControls(e_ControllerAction action,
                                             int32 key,
                                             eControllerType type); // 0x4C8308
    bool GetIsKeyBlank(int32 key, eControllerType type); // 0x4C7E34
};

VALIDATE_SIZE(CControllerConfigManager, 0x4FE4);
VALIDATE_OFFSET(CControllerConfigManager, m_bJoyJustInitialised, 0x0000);
VALIDATE_OFFSET(CControllerConfigManager, m_OldJoyState, 0x0004);
VALIDATE_OFFSET(CControllerConfigManager, m_NewJoyState, 0x0008);
VALIDATE_OFFSET(CControllerConfigManager, m_arrControllerActionName, 0x000C);
VALIDATE_OFFSET(CControllerConfigManager, m_arrJoyButtonState, 0x38EC);
VALIDATE_OFFSET(CControllerConfigManager, ConfigurationForAction, 0x3910);
VALIDATE_OFFSET(CControllerConfigManager,
                m_bStickL_X_Rgh_Lft_MovementBothDown, 0x4FD0);
VALIDATE_OFFSET(CControllerConfigManager, MouseFoundInitSet, 0x4FE0);

// The one instance in the locked build (0xBBBC28, .bss). Defined in
// ControllerConfig.cpp; Pad.cpp already references it as raw storage
// under the same symbol, so integration must drop that extern.
extern CControllerConfigManager ControlsManager;
