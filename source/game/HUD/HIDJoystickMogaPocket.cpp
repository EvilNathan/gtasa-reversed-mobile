// CHIDJoystickMogaPocket — see HIDJoystickMogaPocket.h.
// Reimplemented from the arm64 disassembly of the locked
// target build; addresses in comments are that build's.
// Status: reversed, NOT yet verified on device.

#include "HIDJoystickMogaPocket.h"

// 0x349B8C. Base ctor, then 66 AddMapping calls (TERAMATI,
// in order; button ids 64..67 are the analog axes).
CHIDJoystickMogaPocket::CHIDJoystickMogaPocket(const char* name)
    : CHIDJoystick(name) {
    AddMapping(0, HID_MAPPING_SPRINT);
    AddMapping(7, HID_MAPPING_ACCELERATE);
    AddMapping(1, HID_MAPPING_ATTACK);
    AddMapping(2, HID_MAPPING_JUMP);
    AddMapping(6, HID_MAPPING_BRAKE);
    AddMapping(3, HID_MAPPING_ENTER_CAR);
    AddMapping(5, HID_MAPPING_CAMERA_CLOSER);
    AddMapping(5, HID_MAPPING_CAMERA_FARTHER);
    AddMapping(2, HID_MAPPING_HANDBRAKE);
    AddMapping(4, HID_MAPPING_RADAR);
    AddMapping(3, HID_MAPPING_MISSION_START_AND_CANCEL);
    AddMapping(1, HID_MAPPING_AUTO_HYDRAULICS);
    AddMapping(6, HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE);
    AddMapping(2, HID_MAPPING_WEAPON_ZOOM_IN);
    AddMapping(0, HID_MAPPING_WEAPON_ZOOM_OUT);
    AddMapping(7, HID_MAPPING_ENTER_AND_EXIT_TARGETING);
    AddMapping(0, HID_MAPPING_VEHICLE_BOMB);
    AddMapping(64, HID_MAPPING_VEHICLE_STEER_X);
    AddMapping(65, HID_MAPPING_VEHICLE_STEER_Y);
    AddMapping(66, HID_MAPPING_LOOK_X);
    AddMapping(67, HID_MAPPING_LOOK_Y);
    AddMapping(64, HID_MAPPING_PED_MOVE_X);
    AddMapping(65, HID_MAPPING_PED_MOVE_Y);
    AddMapping(1, HID_MAPPING_MAGNET);
    AddMapping(4, HID_MAPPING_SKIP_CUTSCENE);
    AddMapping(0, HID_MAPPING_SKIP_CUTSCENE);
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
    AddMapping(1, HID_MAPPING_STINGER);
    AddMapping(4, HID_MAPPING_MENU_ACCEPT);
    AddMapping(0, HID_MAPPING_MENU_ACCEPT);
    AddMapping(1, HID_MAPPING_MENU_BACK);
    AddMapping(5, HID_MAPPING_MENU_MAP);
    AddMapping(0, HID_MAPPING_ARCADE_BUTTON);
    AddMapping(5, HID_MAPPING_ARCADE_RESET);
    AddMapping(3, HID_MAPPING_ARCADE_POWER_OFF);
    AddMapping(64, HID_MAPPING_ARCADE_JOYSTICK);
    AddMapping(0, HID_MAPPING_GYM_ACTION);
    AddMapping(6, HID_MAPPING_GYM_EASIER_LEVEL);
    AddMapping(7, HID_MAPPING_GYM_HARDER_LEVEL);
    AddMapping(7, HID_MAPPING_BLACK_JACK_SPLIT);
    AddMapping(2, HID_MAPPING_BLACK_JACK_DOUBLE);
    AddMapping(0, HID_MAPPING_BLACK_JACK_HIT);
    AddMapping(1, HID_MAPPING_BLACK_JACK_STAND);
    AddMapping(1, HID_MAPPING_PLACE_BET);
    AddMapping(2, HID_MAPPING_REMOVE_BET);
    AddMapping(0, HID_MAPPING_WAYPOINT_BLIP);
    AddMapping(9, HID_MAPPING_LOCK_HYDRAULICS);
    AddMapping(0, HID_MAPPING_FLIGHT_PRIMARY_ATTACK);
    AddMapping(1, HID_MAPPING_FLIGHT_SECONDARY_ATTACK);
    AddMapping(1, HID_MAPPING_BASKETBALL_SHOOT);
    AddMapping(6, HID_MAPPING_MAP_ZOOM_IN);
    AddMapping(7, HID_MAPPING_MAP_ZOOM_OUT);
    AddMapping(6, HID_MAPPING_TAKE_COVER_LEFT);
    AddMapping(7, HID_MAPPING_TAKE_COVER_RIGHT);
    AddMapping(6, HID_MAPPING_KISS);
}

// 0x349FD8. Button-id atlas cells (TERAMATI jump table at
// 0x73A3D0): ids 0..3 are (id, 1), 4 is (1, 0), 5 is
// (0, 0), 6 is (0, 2), 7 is (1, 2), 64/65 are (2, 0) and
// 66/67 are (3, 0); every other id leaves the cell as it
// was. name and negated are unused; the scan does not break
// on a match.
CRect CHIDJoystickMogaPocket::FindUVsFromMapping(
    const char* /*name*/, HIDMapping mapping, bool /*negated*/) {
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
            col = 0;
            row = 2;
            break;
        case 7:
            col = 1;
            row = 2;
            break;
        case 64:
        case 65:
            col = 2;
            row = 0;
            break;
        case 66:
        case 67:
            col = 3;
            row = 0;
            break;
        default:
            break;
        }
    }
    const float cell = 0.25f;
    return CRect(col * cell, (row + 1) * cell, (col + 1) * cell,
                 row * cell);
}
