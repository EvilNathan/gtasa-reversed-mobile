#pragma once

#include "SelectScreen.h" // SelectScreen, MenuScreen (minimal),
                          // OSArray, gMobileMenu, CRGBA,
                          // CVector2D, CRect, RwOpenGLVertex

// KeyboardControlsScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:2288 (DWARF; no separate header in
// the original), size 0x2B0, public SelectScreen. All 24
// ledger symbols reimplemented in KeyboardControlsScreen.cpp
// from the arm64 disassembly at 0x35C524..0x361BA8 (locked
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims TERAMATI (DWARF/disassembly) unless marked
// otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - HIDMapping below duplicates HUD/HID.h (only the
//   enumerators this TU names; values TERAMATI from DWARF).
//   HID.h cannot be included next to SelectScreen.h (both
//   define OSArray; MobileMenu.h's minimal MenuScreen also
//   conflicts with MenuScreen.h). Dedupe onto HID.h +
//   MenuScreen.h when those land; DrawTextDirect/DrawQuad are
//   reached via asm-labelled externs until then.
// - MappingStruct (MobileMenu.cpp:2266, size 0x218) and
//   MouseButtons (HIDKeyboard.h:52) are defined here; no
//   canonical header exists yet. OSKeyboardKey is a typedef
//   of an anonymous enum in the original (OSKeyboard.h:13);
//   only KK_ESCAPE is named here, the rest of the enumerator
//   list is BELUM TERBUKTI in this TU (values 0..99 are
//   scanned in Update, 100 is the "mouse" sentinel).
// - RestoreDefaults is declared in DWARF (line 2773) but has
//   no symbol in the locked build (inlined into Update,
//   TERAMATI), so it is a local helper in the .cpp, not
//   declared here. Same for the file-local OnSelectKey
//   callback (0x357C50) and bInputDialogActive (0x8BE8D8).
// - The ctor/dtor have only C2/D2+D0 in the locked build;
//   the compiler here also emits C1/D1 aliases. The nested
//   KeyboardMappingSelection has only D0 there (a tail call
//   to operator delete); ours emits D0/D1/D2 weak.

// HIDMapping (HID.h:28, DWARF values; subset, see note).
enum HIDMapping : int32 {
    HID_MAPPING_UNKNOWN = 0,
    HID_MAPPING_ATTACK = 1,
    HID_MAPPING_SPRINT = 2,
    HID_MAPPING_JUMP = 3,
    HID_MAPPING_CROUCH = 4,
    HID_MAPPING_ENTER_CAR = 5,
    HID_MAPPING_BRAKE = 6,
    HID_MAPPING_HANDBRAKE = 7,
    HID_MAPPING_ACCELERATE = 8,
    HID_MAPPING_CAMERA_CLOSER = 9,
    HID_MAPPING_CAMERA_FARTHER = 10,
    HID_MAPPING_HORN = 11,
    HID_MAPPING_RADIO_PREV_STATION = 12,
    HID_MAPPING_RADIO_NEXT_STATION = 13,
    HID_MAPPING_VITAL_STATS = 14,
    HID_MAPPING_NEXT_WEAPON = 15,
    HID_MAPPING_PREV_WEAPON = 16,
    HID_MAPPING_PED_LOOK_BACK = 18,
    HID_MAPPING_VEHICLE_LOOK_LEFT = 19,
    HID_MAPPING_VEHICLE_LOOK_RIGHT = 20,
    HID_MAPPING_VEHICLE_LOOK_BACK = 21,
    HID_MAPPING_MISSION_START_AND_CANCEL = 22,
    HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE = 23,
    HID_MAPPING_VEHICLE_STEER_X = 24,
    HID_MAPPING_VEHICLE_STEER_LEFT = 26,
    HID_MAPPING_VEHICLE_STEER_RIGHT = 27,
    HID_MAPPING_PED_MOVE_X = 30,
    HID_MAPPING_PED_MOVE_Y = 31,
    HID_MAPPING_AUTO_HYDRAULICS = 32,
    HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE = 33,
    HID_MAPPING_WEAPON_ZOOM_IN = 34,
    HID_MAPPING_WEAPON_ZOOM_OUT = 35,
    HID_MAPPING_ENTER_AND_EXIT_TARGETING = 36,
    HID_MAPPING_VEHICLE_BOMB = 37,
    HID_MAPPING_MAGNET = 40,
    HID_MAPPING_GANG_RECRUIT = 42,
    HID_MAPPING_GANG_IGNORE = 43,
    HID_MAPPING_GANG_FOLLOW = 44,
    HID_MAPPING_GANG_HOLD_POSITION = 45,
    HID_MAPPING_DROP_CRANE = 50,
    HID_MAPPING_DROP_ITEM = 51,
    HID_MAPPING_PHONE = 52,
    HID_MAPPING_NITRO = 53,
    HID_MAPPING_CRANE_UP = 54,
    HID_MAPPING_CRANE_DOWN = 55,
    HID_MAPPING_GRAB = 58,
    HID_MAPPING_STINGER = 59,
    HID_MAPPING_MENU_ACCEPT = 64,
    HID_MAPPING_HELICOPTER_MAGNET_UP = 83,
    HID_MAPPING_HELICOPTER_MAGNET_DOWN = 84,
    HID_MAPPING_LOCK_HYDRAULICS = 85,
    HID_MAPPING_FLIGHT_ASCEND = 86,
    HID_MAPPING_FLIGHT_DESCEND = 87,
    HID_MAPPING_FLIGHT_PRIMARY_ATTACK = 88,
    HID_MAPPING_FLIGHT_SECONDARY_ATTACK = 89,
    HID_MAPPING_FLIGHT_ALT_LEFT = 90,
    HID_MAPPING_FLIGHT_ALT_RIGHT = 91,
    HID_MAPPING_FLIGHT_ALT_UP = 92,
    HID_MAPPING_FLIGHT_ALT_DOWN = 93,
};

// OSKeyboardKey (OSKeyboard.h:13; see note above).
enum OSKeyboardKey : int32 {
    KK_ESCAPE = 0,
};

// MouseButtons (HIDKeyboard.h:52, DWARF enumerators).
enum MouseButtons : int32 {
    LEFT_MOUSE_BUTTON = 0,
    RIGHT_MOUSE_BUTTON = 1,
    MIDDLE_MOUSE_BUTTON = 2,
    MOUSE_WHEEL_FORWARD = 3,
    MOUSE_WHEEL_BACKWARD = 4,
    NUM_MOUSE_BUTTON_MAPPINGS = 5,
};

// MappingStruct (MobileMenu.cpp:2266, size 0x218). Ctors have
// no symbol in the locked build (inlined, TERAMATI): the
// 4-arg ctor copies tag/helpTag into the char arrays (bytes
// past the NUL are uninitialised in the original), stores
// mapping/negate and leaves m_Whitelist empty.
struct MappingStruct {
    char m_szTag[256];     // 0x000
    char m_szHelpTag[256]; // 0x100
    HIDMapping m_Mapping;  // 0x200
    bool m_bNegate;        // 0x204
    // 0x205..0x207 padding
    OSArray<int32> m_Whitelist; // 0x208
};
VALIDATE_SIZE(MappingStruct, 0x218);
VALIDATE_OFFSET(MappingStruct, m_szHelpTag, 0x100);
VALIDATE_OFFSET(MappingStruct, m_Mapping, 0x200);
VALIDATE_OFFSET(MappingStruct, m_bNegate, 0x204);
VALIDATE_OFFSET(MappingStruct, m_Whitelist, 0x208);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class KeyboardControlsScreen : public SelectScreen {
public:
    // KeyboardMappingSelection (MobileMenu.cpp:2294, size
    // 0x20). Ctor inline in the original (no symbol,
    // TERAMATI); implicit dtor (D0 0x360F2C is just operator
    // delete, base dtor empty).
    struct KeyboardMappingSelection : MenuSelection {
        void (*OnSelect)(SelectScreen*, int32); // 0x10
        int32 data;                             // 0x18

        KeyboardMappingSelection(
            const char* tag_,
            void (*onSelect)(SelectScreen*, int32), int32 data_)
            : MenuSelection(tag_), OnSelect(onSelect), data(data_) {}

        void Render(SelectScreen* screen, CVector2D pos,
                    CVector2D size, float alpha) override;
        // 0x360F30
        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x361234 (dt unused)
    };

    OSArray<MappingStruct> m_MappingStructs; // 0x48
    float m_fAnchorY;                        // 0x58
    float m_fScrollY;                        // 0x5C
    CRect m_RectOnFoot;                      // 0x60
    CRect m_RectInCar;                       // 0x70
    CRect m_RectRestoreDefaults;             // 0x80
    bool m_bAutoScroll;                      // 0x90
    // 0x91..0x93 padding
    int32 m_nAdjustmentMode;   // 0x94 (1 = on foot, 2 = vehicle)
    int32 m_nInitialTouchID;   // 0x98 (-1 none, 0/1/2 = rects)
    float m_fHelpOpacityTop;   // 0x9C
    float m_fHelpOpacityBottom; // 0xA0
    float m_fConflictedOpacity; // 0xA4
    bool m_bConflicts;          // 0xA8
    char m_szHelpTop[256];      // 0xA9
    char m_szHelpBottom[256];   // 0x1A9

    KeyboardControlsScreen(); // 0x35C524 (C2 only)
    ~KeyboardControlsScreen() override; // D2 0x35FB20, D0 0x35FBC8

    void DoOnFootMappings();  // 0x35C634
    void DoVehicleMappings(); // 0x35DCBC
    // Adds each mapping's struct index to the other's
    // whitelist (last matching struct wins, TERAMATI).
    void WhitelistAdd(HIDMapping a, HIDMapping b); // 0x360C48
    GxtChar* GetMappingFromTag(const char* tag);    // 0x361498
    bool IsConflictedControl(const char* tag);      // 0x361398
    void ManageScrolling(float dt);                 // 0x361850
    void RemapKey(OSKeyboardKey key, MouseButtons mouse);
    // 0x36154C

    void Update(float dt) override; // 0x35FC78
    void Render(int) override;      // 0x3600F8 (arg forwarded)
    void OnBack() override;         // 0x360A58

    float GetMenuLeft() override;    // 0x360ABC (20)
    bool LoopSelections() override;  // 0x360AC4 (false)
    float GetScrollY() override;     // 0x360ACC
    float GetStartY() override;      // 0x360AD4 (120)
    float GetYSize(int index) override; // 0x360AE0 (index unused)
    float GetEndY() override;        // 0x360B30 (410)
    CRect GetScissorRect() override; // 0x360B3C
    bool IsScrolling() override;     // 0x360BD8
};

VALIDATE_SIZE(KeyboardControlsScreen, 0x2B0);
VALIDATE_OFFSET(KeyboardControlsScreen, m_MappingStructs, 0x48);
VALIDATE_OFFSET(KeyboardControlsScreen, m_fAnchorY, 0x58);
VALIDATE_OFFSET(KeyboardControlsScreen, m_fScrollY, 0x5C);
VALIDATE_OFFSET(KeyboardControlsScreen, m_RectOnFoot, 0x60);
VALIDATE_OFFSET(KeyboardControlsScreen, m_RectInCar, 0x70);
VALIDATE_OFFSET(KeyboardControlsScreen, m_RectRestoreDefaults, 0x80);
VALIDATE_OFFSET(KeyboardControlsScreen, m_bAutoScroll, 0x90);
VALIDATE_OFFSET(KeyboardControlsScreen, m_nAdjustmentMode, 0x94);
VALIDATE_OFFSET(KeyboardControlsScreen, m_nInitialTouchID, 0x98);
VALIDATE_OFFSET(KeyboardControlsScreen, m_fHelpOpacityTop, 0x9C);
VALIDATE_OFFSET(KeyboardControlsScreen, m_fHelpOpacityBottom, 0xA0);
VALIDATE_OFFSET(KeyboardControlsScreen, m_fConflictedOpacity, 0xA4);
VALIDATE_OFFSET(KeyboardControlsScreen, m_bConflicts, 0xA8);
VALIDATE_OFFSET(KeyboardControlsScreen, m_szHelpTop, 0xA9);
VALIDATE_OFFSET(KeyboardControlsScreen, m_szHelpBottom, 0x1A9);
VALIDATE_SIZE(KeyboardControlsScreen::KeyboardMappingSelection, 0x20);
VALIDATE_OFFSET(KeyboardControlsScreen::KeyboardMappingSelection,
                OnSelect, 0x10);
VALIDATE_OFFSET(KeyboardControlsScreen::KeyboardMappingSelection,
                data, 0x18);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
