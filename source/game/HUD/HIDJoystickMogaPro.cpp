// CHIDJoystickMogaPro — see HIDJoystickMogaPro.h.
// Reimplemented from the arm64 disassembly of the locked
// target build; addresses in comments are that build's.
// Status: reversed, NOT yet verified on device.

#include "HIDJoystickMogaPro.h"

#include <cstring>

// 0x34A100. Base ctor, then 90 AddMapping calls (TERAMATI,
// in order; button ids 64..69 are the analog axes/triggers).
CHIDJoystickMogaPro::CHIDJoystickMogaPro(const char* name)
    : CHIDJoystick(name) {
    AddMapping(0, HID_MAPPING_SPRINT);
    AddMapping(0, HID_MAPPING_ACCELERATE);
    AddMapping(1, HID_MAPPING_ATTACK);
    AddMapping(2, HID_MAPPING_JUMP);
    AddMapping(2, HID_MAPPING_BRAKE);
    AddMapping(3, HID_MAPPING_ENTER_CAR);
    AddMapping(5, HID_MAPPING_CAMERA_CLOSER);
    AddMapping(5, HID_MAPPING_CAMERA_FARTHER);
    AddMapping(8, HID_MAPPING_RADIO_PREV_STATION);
    AddMapping(9, HID_MAPPING_RADIO_NEXT_STATION);
    AddMapping(6, HID_MAPPING_VITAL_STATS);
    AddMapping(68, HID_MAPPING_PREV_WEAPON);
    AddMapping(7, HID_MAPPING_HANDBRAKE);
    AddMapping(69, HID_MAPPING_NEXT_WEAPON);
    AddMapping(12, HID_MAPPING_CROUCH);
    AddMapping(12, HID_MAPPING_HORN);
    AddMapping(13, HID_MAPPING_PED_LOOK_BACK);
    AddMapping(4, HID_MAPPING_RADAR);
    AddMapping(68, HID_MAPPING_VEHICLE_LOOK_LEFT);
    AddMapping(69, HID_MAPPING_VEHICLE_LOOK_RIGHT);
    AddMapping(3, HID_MAPPING_MISSION_START_AND_CANCEL);
    AddMapping(13, HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE);
    AddMapping(1, HID_MAPPING_AUTO_HYDRAULICS);
    AddMapping(6, HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE);
    AddMapping(68, HID_MAPPING_WEAPON_ZOOM_IN);
    AddMapping(69, HID_MAPPING_WEAPON_ZOOM_OUT);
    AddMapping(7, HID_MAPPING_ENTER_AND_EXIT_TARGETING);
    AddMapping(10, HID_MAPPING_VEHICLE_BOMB);
    AddMapping(68, HID_MAPPING_TURRET_LEFT);
    AddMapping(69, HID_MAPPING_TURRET_RIGHT);
    AddMapping(64, HID_MAPPING_VEHICLE_STEER_X);
    AddMapping(65, HID_MAPPING_VEHICLE_STEER_Y);
    AddMapping(66, HID_MAPPING_LOOK_X);
    AddMapping(67, HID_MAPPING_LOOK_Y);
    AddMapping(64, HID_MAPPING_PED_MOVE_X);
    AddMapping(65, HID_MAPPING_PED_MOVE_Y);
    AddMapping(1, HID_MAPPING_MAGNET);
    AddMapping(4, HID_MAPPING_SKIP_CUTSCENE);
    AddMapping(0, HID_MAPPING_SKIP_CUTSCENE);
    AddMapping(10, HID_MAPPING_GANG_RECRUIT);
    AddMapping(11, HID_MAPPING_GANG_IGNORE);
    AddMapping(8, HID_MAPPING_GANG_FOLLOW);
    AddMapping(9, HID_MAPPING_GANG_HOLD_POSITION);
    AddMapping(65, HID_MAPPING_RHYTHM_UP);
    AddMapping(65, HID_MAPPING_RHYTHM_DOWN);
    AddMapping(64, HID_MAPPING_RHYTHM_LEFT);
    AddMapping(64, HID_MAPPING_RHYTHM_RIGHT);
    AddMapping(1, HID_MAPPING_DROP_CRANE);
    AddMapping(3, HID_MAPPING_DROP_ITEM);
    AddMapping(6, HID_MAPPING_PHONE);
    AddMapping(1, HID_MAPPING_NITRO);
    AddMapping(2, HID_MAPPING_CRANE_UP);
    AddMapping(0, HID_MAPPING_CRANE_DOWN);
    AddMapping(0, HID_MAPPING_ACCEPT);
    AddMapping(3, HID_MAPPING_CANCEL);
    AddMapping(7, HID_MAPPING_GRAB);
    AddMapping(1, HID_MAPPING_STINGER);
    AddMapping(9, HID_MAPPING_MENU_DOWN);
    AddMapping(8, HID_MAPPING_MENU_UP);
    AddMapping(10, HID_MAPPING_MENU_LEFT);
    AddMapping(11, HID_MAPPING_MENU_RIGHT);
    AddMapping(4, HID_MAPPING_MENU_ACCEPT);
    AddMapping(0, HID_MAPPING_MENU_ACCEPT);
    AddMapping(1, HID_MAPPING_MENU_BACK);
    AddMapping(5, HID_MAPPING_MENU_MAP);
    AddMapping(0, HID_MAPPING_ARCADE_BUTTON);
    AddMapping(5, HID_MAPPING_ARCADE_RESET);
    AddMapping(3, HID_MAPPING_ARCADE_POWER_OFF);
    AddMapping(64, HID_MAPPING_ARCADE_JOYSTICK);
    AddMapping(0, HID_MAPPING_GYM_ACTION);
    AddMapping(10, HID_MAPPING_GYM_EASIER_LEVEL);
    AddMapping(11, HID_MAPPING_GYM_HARDER_LEVEL);
    AddMapping(7, HID_MAPPING_BLACK_JACK_SPLIT);
    AddMapping(2, HID_MAPPING_BLACK_JACK_DOUBLE);
    AddMapping(0, HID_MAPPING_BLACK_JACK_HIT);
    AddMapping(1, HID_MAPPING_BLACK_JACK_STAND);
    AddMapping(1, HID_MAPPING_PLACE_BET);
    AddMapping(2, HID_MAPPING_REMOVE_BET);
    AddMapping(0, HID_MAPPING_WAYPOINT_BLIP);
    AddMapping(8, HID_MAPPING_HELICOPTER_MAGNET_UP);
    AddMapping(9, HID_MAPPING_HELICOPTER_MAGNET_DOWN);
    AddMapping(13, HID_MAPPING_LOCK_HYDRAULICS);
    AddMapping(7, HID_MAPPING_FLIGHT_PRIMARY_ATTACK);
    AddMapping(1, HID_MAPPING_FLIGHT_SECONDARY_ATTACK);
    AddMapping(1, HID_MAPPING_BASKETBALL_SHOOT);
    AddMapping(6, HID_MAPPING_MAP_ZOOM_IN);
    AddMapping(7, HID_MAPPING_MAP_ZOOM_OUT);
    AddMapping(6, HID_MAPPING_TAKE_COVER_LEFT);
    AddMapping(7, HID_MAPPING_TAKE_COVER_RIGHT);
    AddMapping(6, HID_MAPPING_KISS);
}

// 0x34A6CC. Button-id atlas cells (TERAMATI jump table at
// 0x73A4E0): ids 0..3 are (id, 1), 4 is (1, 0), 5 is
// (0, 0), 6 is (2, 2), 7 is (3, 2), 8 is (4, 3), 9 is
// (1, 3), 10 is (2, 3), 11 is (3, 3), 12 is (0, 5), 13 is
// (0, 6), 64/65 are (0, 3), 66/67 are (0, 4), 68 is (0, 2)
// and 69 is (1, 2); every other id leaves the cell as it
// was. negated is unused; the scan does not break on a
// match. The widget-name overrides run afterwards, in the
// original strstr order (see the header for the down/none
// quirks).
CRect CHIDJoystickMogaPro::FindUVsFromMapping(const char* name,
                                              HIDMapping mapping,
                                              bool /*negated*/) {
    int32 col = 0;
    int32 row = 0;
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        switch (entry.nButtonID) {
        case 0:
        case 1:
        case 2:
        case 3:
            row = 1;
            col = entry.nButtonID;
            break;
        case 4:
            row = 0;
            col = 1;
            break;
        case 5:
            col = 0;
            row = 0;
            break;
        case 6:
            col = 2;
            row = 2;
            break;
        case 7:
            row = 2;
            col = 3;
            break;
        case 8:
            row = 3;
            col = 4;
            break;
        case 9:
            row = 3;
            col = 1;
            break;
        case 10:
            row = 3;
            col = 2;
            break;
        case 11:
            col = 3;
            row = 3;
            break;
        case 12:
            col = 0;
            row = 5;
            break;
        case 13:
            col = 0;
            row = 6;
            break;
        case 64:
        case 65:
            col = 0;
            row = 3;
            break;
        case 66:
        case 67:
            col = 0;
            row = 4;
            break;
        case 68:
            col = 0;
            row = 2;
            break;
        case 69:
            row = 2;
            col = 1;
            break;
        default:
            break;
        }
    }
    if (name) {
        if (std::strstr(name, "widget_ped_move_left")) {
            row = 5;
            col = 2;
        } else if (std::strstr(name, "widget_ped_move_right")) {
            row = 5;
            col = 3;
        } else if (std::strstr(name, "widget_vehicle_steer_left")) {
            row = 5;
            col = 2;
        } else if (std::strstr(name, "widget_vehicle_steer_right")) {
            row = 5;
            col = 3;
        } else if (std::strstr(name, "widget_ped_move_up")) {
            col = 4;
            row = 5;
        } else if (std::strstr(name, "widget_ped_move_down")) {
            col = 1; row = 5; // csinc w21,w21,wzr,eq:
            // match (ne) -> col 1 (TERAMATI 0x34A8CC)
        }
        // No else: a non-matching name keeps the scanned cell
        // (r17 hud _w, name "test": orig col 3, rev col 1).
    }
    const float cell = 0.125f;
    return CRect(col * cell, (row + 1) * cell, (col + 1) * cell,
                 row * cell);
}
