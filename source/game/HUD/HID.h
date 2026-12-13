#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D

#include <cstring>

// CHID — FrontEnd/HID.cpp in the original (DWARF HID.h:191,
// byte_size 0x08, vtable 21 slots incl. the two destructor slots
// at 0x825030). All 36 ledger CHID symbols reimplemented in
// HID.cpp from the arm64 disassembly at 0x342384..0x34737C of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device.
//
// Layout, enum values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Statics are protected in the original; public here so tests and
// VALIDATE_OFFSET can name them (layout/mangling unaffected).
// Header-inline accessors declared in DWARF but with no symbol in
// the binary are defined inline below (INFERENSI from the names).
//
// NOTE (integration/dedupe, coordinator): this header is the
// canonical CHID/HIDMapping/HIDInputType/MappingPair definition.
// HUD/Widget.h and HUD/TouchInterface.h carry minimal copies of
// HIDMapping + CHID (and Widget.h a minimal CSprite2d, copied
// below); including this header next to either is a redefinition
// until the coordinator dedupes them onto this header. Core/Pad.cpp
// reaches CHID through asm labels and will duplicate at
// integration. Do not include Widget.h/TouchInterface.h here.
//
// Quirks kept (TERAMATI):
// - GetMappingByName returns the table INDEX (not m_Mapping) and
//   compares with strcasecmp; not found returns 0 (UNKNOWN).
// - Mapping names 98..103 carry an "HID_" prefix, the rest don't.
// - GetInputType with no instance returns 0 (HID_INPUT_TYPE_TOUCH)
//   because the null instance pointer is returned as the enum.
// - m_GamepadType initialises to {-1, 0, 0, 0}.
// - The deleting destructor (D0, 0x347378) is a bare `brk #1`
//   trap (abstract class, unreachable); the compiler-generated D0
//   here deletes normally. Quirk noted, not kept.

// HIDMapping (DWARF HID.h, size 4, values TERAMATI).
enum HIDMapping {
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
    HID_MAPPING_RADAR = 17,
    HID_MAPPING_PED_LOOK_BACK = 18,
    HID_MAPPING_VEHICLE_LOOK_LEFT = 19,
    HID_MAPPING_VEHICLE_LOOK_RIGHT = 20,
    HID_MAPPING_VEHICLE_LOOK_BACK = 21,
    HID_MAPPING_MISSION_START_AND_CANCEL = 22,
    HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE = 23,
    HID_MAPPING_VEHICLE_STEER_X = 24,
    HID_MAPPING_VEHICLE_STEER_Y = 25,
    HID_MAPPING_VEHICLE_STEER_LEFT = 26,
    HID_MAPPING_VEHICLE_STEER_RIGHT = 27,
    HID_MAPPING_LOOK_X = 28,
    HID_MAPPING_LOOK_Y = 29,
    HID_MAPPING_PED_MOVE_X = 30,
    HID_MAPPING_PED_MOVE_Y = 31,
    HID_MAPPING_AUTO_HYDRAULICS = 32,
    HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE = 33,
    HID_MAPPING_WEAPON_ZOOM_IN = 34,
    HID_MAPPING_WEAPON_ZOOM_OUT = 35,
    HID_MAPPING_ENTER_AND_EXIT_TARGETING = 36,
    HID_MAPPING_VEHICLE_BOMB = 37,
    HID_MAPPING_TURRET_LEFT = 38,
    HID_MAPPING_TURRET_RIGHT = 39,
    HID_MAPPING_MAGNET = 40,
    HID_MAPPING_SKIP_CUTSCENE = 41,
    HID_MAPPING_GANG_RECRUIT = 42,
    HID_MAPPING_GANG_IGNORE = 43,
    HID_MAPPING_GANG_FOLLOW = 44,
    HID_MAPPING_GANG_HOLD_POSITION = 45,
    HID_MAPPING_RHYTHM_UP = 46,
    HID_MAPPING_RHYTHM_DOWN = 47,
    HID_MAPPING_RHYTHM_LEFT = 48,
    HID_MAPPING_RHYTHM_RIGHT = 49,
    HID_MAPPING_DROP_CRANE = 50,
    HID_MAPPING_DROP_ITEM = 51,
    HID_MAPPING_PHONE = 52,
    HID_MAPPING_NITRO = 53,
    HID_MAPPING_CRANE_UP = 54,
    HID_MAPPING_CRANE_DOWN = 55,
    HID_MAPPING_ACCEPT = 56,
    HID_MAPPING_CANCEL = 57,
    HID_MAPPING_GRAB = 58,
    HID_MAPPING_STINGER = 59,
    HID_MAPPING_MENU_DOWN = 60,
    HID_MAPPING_MENU_UP = 61,
    HID_MAPPING_MENU_LEFT = 62,
    HID_MAPPING_MENU_RIGHT = 63,
    HID_MAPPING_MENU_ACCEPT = 64,
    HID_MAPPING_MENU_BACK = 65,
    HID_MAPPING_MENU_MAP = 66,
    HID_MAPPING_ARCADE_BUTTON = 67,
    HID_MAPPING_ARCADE_POWER_OFF = 68,
    HID_MAPPING_ARCADE_RESET = 69,
    HID_MAPPING_ARCADE_JOYSTICK = 70,
    HID_MAPPING_GYM_ACTION = 71,
    HID_MAPPING_GYM_EASIER_LEVEL = 72,
    HID_MAPPING_GYM_HARDER_LEVEL = 73,
    HID_MAPPING_BLACK_JACK_SPLIT = 74,
    HID_MAPPING_BLACK_JACK_DOUBLE = 75,
    HID_MAPPING_BLACK_JACK_HIT = 76,
    HID_MAPPING_BLACK_JACK_STAND = 77,
    HID_MAPPING_PLACE_BET = 78,
    HID_MAPPING_REMOVE_BET = 79,
    HID_MAPPING_NEXT_TARGET = 80,
    HID_MAPPING_PREV_TARGET = 81,
    HID_MAPPING_WAYPOINT_BLIP = 82,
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
    HID_MAPPING_BASKETBALL_SHOOT = 94,
    HID_MAPPING_BUNNY_HOP = 95,
    HID_MAPPING_MAP_ZOOM_IN = 96,
    HID_MAPPING_MAP_ZOOM_OUT = 97,
    HID_MAPPING_ALT_ATTACK = 98,
    HID_MAPPING_BLOCK = 99,
    HID_MAPPING_TAKE_COVER_LEFT = 100,
    HID_MAPPING_TAKE_COVER_RIGHT = 101,
    HID_MAPPING_TOGGLE_LANDING_GEAR = 102,
    HID_MAPPING_KISS = 103,
    HID_MAPPING_DANCING_UP = 104,
    HID_MAPPING_DANCING_DOWN = 105,
    HID_MAPPING_DANCING_LEFT = 106,
    HID_MAPPING_DANCING_RIGHT = 107,
    HID_MAPPING_REPLAY = 108,
    NUM_HID_MAPPINGS = 109,
};

// HIDInputType (DWARF HID.h:165, size 4, values TERAMATI).
enum HIDInputType {
    HID_INPUT_TYPE_TOUCH = 0,
    HID_INPUT_TYPE_JOYPAD = 1,
    HID_INPUT_TYPE_KEYBOARD = 2,
    NUM_HID_INPUT_TYPES = 3,
};

// OSGamepadType (DWARF OSGamepad.h:28 typedef of anonymous enum,
// size 4, values TERAMATI). Only what CHID switches on is claimed
// complete; -1 is used as "none" in m_GamepadType.
enum OSGamepadType {
    OSGT_Xbox360 = 0,
    OSGT_XperiaPlay = 1,
    OSGT_60beat = 2,
    OSGT_Gamestop = 3,
    OSGT_Moga = 4,
    OSGT_Generic = 5,
    OSGT_Nyko = 6,
    OSGT_MogaPro = 7,
    OSGT_PS3 = 8,
    OSGT_IOSExtended = 9,
    OSGT_IOSSimple = 10,
    OSGT_IOSMicro = 11,
    OSGT_AmazonRemote = 12,
    OSGT_AmazonGamepad = 13,
    OSGT_AndroidTV = 14,
};

// MappingPair (DWARF HID.h:175, size 0x84). Ctors have no symbols
// (inline in the original, INFERENSI); the CHID ctor copies the
// name bytes into m_szMapping and the whole 0x84 struct into the
// array, so bytes past the NUL are uninitialised in the original.
struct MappingPair {
    HIDMapping m_Mapping;   // 0x00
    char m_szMapping[128];  // 0x04

    MappingPair() = default;
    MappingPair(HIDMapping mapping, const char* name)
        : m_Mapping(mapping) {
        std::strcpy(m_szMapping, name);
    }
};
VALIDATE_SIZE(MappingPair, 0x84);
VALIDATE_OFFSET(MappingPair, m_Mapping, 0x0);
VALIDATE_OFFSET(MappingPair, m_szMapping, 0x4);

// OSArray<T> minimal (DWARF LIBArray.h:19, size 0x10; field names
// and offsets TERAMATI). Only the layout is claimed: the original
// Add/Reserve/~OSArray are separate symbols (not CHID ledger) and
// are not reimplemented here; HID.cpp reproduces the inlined Add
// growth TERAMATI in the CHID ctor. Dedupe: whoever reverses
// OSArray replaces this with the canonical template.
template <typename T>
struct OSArray {
    uint32 numAlloced; // 0x00
    uint32 numEntries; // 0x04
    T* dataPtr;        // 0x08
};
VALIDATE_SIZE(OSArray<MappingPair>, 0x10);
VALIDATE_OFFSET(OSArray<MappingPair>, numAlloced, 0x0);
VALIDATE_OFFSET(OSArray<MappingPair>, numEntries, 0x4);
VALIDATE_OFFSET(OSArray<MappingPair>, dataPtr, 0x8);

// CSprite2d minimal (size 8, one texture pointer; copy of the
// HUD/Widget.h minimal, see dedupe note above). Only the type is
// needed for the GetHelpSprite signature.
class CSprite2d {
public:
    void* m_pTexture; // 0x00 (RwTexture*)
};
VALIDATE_SIZE(CSprite2d, 0x8);

class CHID {
public:
    // Statics (addresses TERAMATI from nm).
    static CHID* m_pInstance[4];              // 0x8BE6F0
    static int32 m_nDeadFrames;               // 0x8BE710
    static OSArray<MappingPair> m_MappingPairs; // 0x8BE718
    static int32 currentInstanceIndex;        // 0x8BE728
    static OSGamepadType m_GamepadType[4];    // 0x85DDE0, {-1,0,0,0}
    static bool bAllowKeyboardInstance;       // 0x85DDF0, true

    // Virtual interface, DWARF order = vtable slot order
    // (TERAMATI from the dispatch offsets in HID.cpp).
    virtual bool InternalImplements(HIDMapping mapping) = 0;      // slot 0
    virtual bool InternalReplaces(HIDMapping mapping) = 0;        // slot 1
    virtual bool InternalIsDoubleTapped(HIDMapping mapping) = 0;  // slot 2
    virtual bool InternalIsJustPressed(HIDMapping mapping) = 0;   // slot 3
    virtual bool InternalIsPressed(HIDMapping mapping,
                                   float* value) = 0;             // slot 4
    virtual bool InternalIsReleased(HIDMapping mapping) = 0;      // slot 5
    virtual HIDInputType InternalGetInputType() = 0;              // slot 6
    virtual void InternalCacheAnalogValues(uint32 instance);      // slot 7
    virtual void InternalDrawHelpIcon(const char* name,
                                      HIDMapping mapping, float x,
                                      float y, float z, int32 type,
                                      bool flag);                 // slot 8
    virtual CSprite2d* InternalGetHelpSprite(const char* name,
                                             HIDMapping mapping,
                                             CVector2D* pos,
                                             CVector2D* size);    // slot 9
    virtual bool InternalIsReleasedPositive(HIDMapping mapping);  // slot 10
    virtual bool InternalIsReleasedNegative(HIDMapping mapping);  // slot 11
    virtual bool InternalIsPressedPositive(HIDMapping mapping);   // slot 12
    virtual bool InternalIsPressedNegative(HIDMapping mapping);   // slot 13
    virtual bool InternalMappingIsAnalog(HIDMapping mapping);     // slot 14
    virtual float InternalGetMappingWeight(HIDMapping mapping);   // slot 15
    virtual void InternalFlushQueuedText();                       // slot 16
    virtual void InternalRemoveQueuedText();                      // slot 17
    virtual void InternalUpdate();                                // slot 18
    virtual ~CHID();                                              // slots 19/20

    CHID();

    // Static facade. The pressed/released family returns false
    // while m_nDeadFrames > 0 (TERAMATI); Implements/Replaces/
    // MappingIsAnalog/GetMappingWeight/DrawHelpIcon/GetHelpSprite/
    // Flush/Remove/GetInputType do not check it.
    static void CheckForInputChange();
    static HIDMapping GetMappingByName(const char* name);
    static bool Implements(HIDMapping mapping);
    static bool Replaces(HIDMapping mapping);
    static bool IsDoubleTapped(HIDMapping mapping);
    static bool IsJustPressed(HIDMapping mapping);
    static bool IsPressed(HIDMapping mapping, float* value);
    static bool IsReleased(HIDMapping mapping);
    static bool IsReleasedPositive(HIDMapping mapping);
    static bool IsReleasedNegative(HIDMapping mapping);
    static bool IsPressedPositive(HIDMapping mapping);
    static bool IsPressedNegative(HIDMapping mapping);
    static bool MappingIsAnalog(HIDMapping mapping);
    static float GetMappingWeight(HIDMapping mapping);
    static HIDInputType GetInputType();
    static void DrawHelpIcon(const char* name, HIDMapping mapping,
                             float x, float y, float z, int32 type,
                             bool flag);
    static CSprite2d* GetHelpSprite(const char* name,
                                    HIDMapping mapping,
                                    CVector2D* pos, CVector2D* size);
    static void FlushQueuedText();
    static void RemoveQueuedText();
    static bool Use360ClassicVitalStatsHack();
    static void Update();

    // Declared in DWARF, no symbol in the binary (inline in the
    // original, INFERENSI from the names; GetMappingName bounds
    // handling BELUM TERBUKTI).
    static CHID* GetInstance() {
        return m_pInstance[currentInstanceIndex];
    }
    static const char* GetMappingName(HIDMapping mapping) {
        if (mapping < 0 ||
            static_cast<uint32>(mapping) >= m_MappingPairs.numEntries)
            return "";
        return m_MappingPairs.dataPtr[mapping].m_szMapping;
    }
    static bool Use360ClassicSchemeSniperHack() { return false; }
    static void SetDeadFrames(uint32 frames) {
        m_nDeadFrames = static_cast<int32>(frames);
    }
    static void SetInstanceIndex(int32 index) {
        currentInstanceIndex = index;
    }
    static int32 GetInstanceIndex() { return currentInstanceIndex; }
};
VALIDATE_SIZE(CHID, 0x8);
