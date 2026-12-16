// CHIDKeyboardPC — see HIDKeyboardPC.h. Reimplemented from
// the arm64 disassembly of the locked target build; addresses
// in comments are that build's. Status: reversed, NOT yet
// verified on device.

#include "HIDKeyboardPC.h"

// 0x351620. Base ctor, defaults, then disk mappings override
// them when the file exists (TERAMATI call order).
CHIDKeyboardPC::CHIDKeyboardPC(const char* name)
    : CHIDKeyboard(name) {
    DoDefaultMappings();
    LoadMappingsFromDisk(true);
}

// 0x351660. 96 AddMapping calls (TERAMATI, in order);
// keyboard-only entries carry MouseButton -1 and key KK_MAX
// marks mouse-only entries.
void CHIDKeyboardPC::DoDefaultMappings() {
    m_Mappings.numEntries = 0;
    AddMapping(KK_LEFTSHIFT, HID_MAPPING_SPRINT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_W, HID_MAPPING_ACCELERATE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_ATTACK, false, LEFT_MOUSE_BUTTON);
    AddMapping(KK_SPACE, HID_MAPPING_JUMP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_S, HID_MAPPING_BRAKE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_TAB, HID_MAPPING_ENTER_CAR, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_CAMERA_CLOSER, false, MOUSE_WHEEL_FORWARD);
    AddMapping(KK_MAX, HID_MAPPING_CAMERA_FARTHER, false, MOUSE_WHEEL_BACKWARD);
    AddMapping(KK_3, HID_MAPPING_RADIO_PREV_STATION, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_4, HID_MAPPING_RADIO_NEXT_STATION, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_RADIO_NEXT_STATION, false, MIDDLE_MOUSE_BUTTON);
    AddMapping(KK_LEFTCONTROL, HID_MAPPING_VITAL_STATS, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_1, HID_MAPPING_PREV_WEAPON, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_2, HID_MAPPING_NEXT_WEAPON, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_NEXT_WEAPON, false, RIGHT_MOUSE_BUTTON);
    AddMapping(KK_MAX, HID_MAPPING_HANDBRAKE, false, RIGHT_MOUSE_BUTTON);
    AddMapping(KK_C, HID_MAPPING_CROUCH, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_V, HID_MAPPING_HORN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_PED_LOOK_BACK, false, MIDDLE_MOUSE_BUTTON);
    AddMapping(KK_Q, HID_MAPPING_VEHICLE_LOOK_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_VEHICLE_LOOK_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_SPACE, HID_MAPPING_VEHICLE_LOOK_BACK, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_MISSION_START_AND_CANCEL, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_C, HID_MAPPING_AUTO_HYDRAULICS, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_WEAPON_ZOOM_IN, false, MOUSE_WHEEL_FORWARD);
    AddMapping(KK_MAX, HID_MAPPING_WEAPON_ZOOM_OUT, false, MOUSE_WHEEL_BACKWARD);
    AddMapping(KK_Q, HID_MAPPING_ENTER_AND_EXIT_TARGETING, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_VEHICLE_BOMB, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_A, HID_MAPPING_VEHICLE_STEER_X, true, static_cast<MouseButtons>(-1));
    AddMapping(KK_D, HID_MAPPING_VEHICLE_STEER_X, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_A, HID_MAPPING_VEHICLE_STEER_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_D, HID_MAPPING_VEHICLE_STEER_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_A, HID_MAPPING_PED_MOVE_X, true, static_cast<MouseButtons>(-1));
    AddMapping(KK_D, HID_MAPPING_PED_MOVE_X, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_S, HID_MAPPING_PED_MOVE_Y, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_W, HID_MAPPING_PED_MOVE_Y, true, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_MAGNET, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_SPACE, HID_MAPPING_SKIP_CUTSCENE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ENTER, HID_MAPPING_SKIP_CUTSCENE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_GANG_RECRUIT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_GANG_IGNORE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_GANG_FOLLOW, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_GANG_HOLD_POSITION, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWUP, HID_MAPPING_RHYTHM_UP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWDOWN, HID_MAPPING_RHYTHM_DOWN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWLEFT, HID_MAPPING_RHYTHM_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWRIGHT, HID_MAPPING_RHYTHM_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_DROP_CRANE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_DROP_ITEM, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_PHONE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_X, HID_MAPPING_NITRO, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_C, HID_MAPPING_CRANE_UP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_Z, HID_MAPPING_CRANE_DOWN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_SPACE, HID_MAPPING_ACCEPT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ENTER, HID_MAPPING_ACCEPT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ESCAPE, HID_MAPPING_CANCEL, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_GRAB, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_STINGER, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_S, HID_MAPPING_MENU_DOWN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWDOWN, HID_MAPPING_MENU_DOWN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_W, HID_MAPPING_MENU_UP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWUP, HID_MAPPING_MENU_UP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_A, HID_MAPPING_MENU_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWLEFT, HID_MAPPING_MENU_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_D, HID_MAPPING_MENU_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWRIGHT, HID_MAPPING_MENU_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_SPACE, HID_MAPPING_MENU_ACCEPT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ENTER, HID_MAPPING_MENU_ACCEPT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ESCAPE, HID_MAPPING_MENU_BACK, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_BACKSPACE, HID_MAPPING_MENU_BACK, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_E, HID_MAPPING_GYM_ACTION, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_Z, HID_MAPPING_GYM_EASIER_LEVEL, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_C, HID_MAPPING_GYM_HARDER_LEVEL, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_W, HID_MAPPING_BLACK_JACK_SPLIT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_D, HID_MAPPING_BLACK_JACK_DOUBLE, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_A, HID_MAPPING_BLACK_JACK_HIT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_S, HID_MAPPING_BLACK_JACK_STAND, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_C, HID_MAPPING_PLACE_BET, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_Z, HID_MAPPING_REMOVE_BET, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_C, HID_MAPPING_HELICOPTER_MAGNET_UP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_Z, HID_MAPPING_HELICOPTER_MAGNET_DOWN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_LEFTSHIFT, HID_MAPPING_LOCK_HYDRAULICS, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_RIGHTSHIFT, HID_MAPPING_LOCK_HYDRAULICS, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_MAX, HID_MAPPING_FLIGHT_ASCEND, false, LEFT_MOUSE_BUTTON);
    AddMapping(KK_MAX, HID_MAPPING_FLIGHT_DESCEND, false, RIGHT_MOUSE_BUTTON);
    AddMapping(KK_E, HID_MAPPING_FLIGHT_PRIMARY_ATTACK, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_Q, HID_MAPPING_FLIGHT_SECONDARY_ATTACK, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWLEFT, HID_MAPPING_FLIGHT_ALT_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWRIGHT, HID_MAPPING_FLIGHT_ALT_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWUP, HID_MAPPING_FLIGHT_ALT_UP, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_ARROWDOWN, HID_MAPPING_FLIGHT_ALT_DOWN, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_A, HID_MAPPING_TAKE_COVER_LEFT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_D, HID_MAPPING_TAKE_COVER_RIGHT, false, static_cast<MouseButtons>(-1));
    AddMapping(KK_R, HID_MAPPING_KISS, false, static_cast<MouseButtons>(-1));
}

// 0x351F78. Mouse-button atlas cells (TERAMATI tables at
// 0x73AB20/0x73AB40): LMB (1,0), RMB (2,0), MMB (0,1),
// wheel forward (1,1), wheel backward (1,1). name/negated
// are unused; the scan does not break on a match.
CRect CHIDKeyboardPC::FindUVsFromMapping(const char* /*name*/,
                                         HIDMapping mapping,
                                         bool /*negated*/) {
    static const int32 kCol[NUM_MOUSE_BUTTON_MAPPINGS] = {1, 2, 0, 1, 1};
    static const int32 kRow[NUM_MOUSE_BUTTON_MAPPINGS] = {0, 0, 1, 1, 1};
    int32 col = 0;
    int32 row = 0;
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping == mapping &&
            static_cast<uint32>(entry.MouseButton) <=
                MOUSE_WHEEL_BACKWARD) {
            col = kCol[entry.MouseButton];
            row = kRow[entry.MouseButton];
        }
    }
    const float cell = 0.33333f; // 0x73AB14, bits 0x3EAAAA3B
    return CRect(col * cell, (row + 1) * cell, (col + 1) * cell,
                 row * cell);
}
