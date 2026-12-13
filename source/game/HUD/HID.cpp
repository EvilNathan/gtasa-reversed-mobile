// CHID — see HID.h. Reimplemented from the arm64 disassembly of
// the locked target build; addresses in comments are that build's.
// Status: reversed, NOT yet verified on device.

#include "HID.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <strings.h> // strcasecmp

// External, not yet reversed (asm labels = original mangled
// names; OSKeyboardKey is passed as int, only its mangling is
// claimed).
bool LIB_KeyboardPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey"); // 0x327114
int32 LIB_PointerGetButton(int32 pointer, int32 button)
    asm("_Z20LIB_PointerGetButtonii"); // 0x32703C
int32 OS_PointerGetNumber()
    asm("_Z19OS_PointerGetNumberv"); // 0x320844
int32 OS_PointerGetType(int32 pointer)
    asm("_Z17OS_PointerGetTypei"); // 0x320850
bool OS_GamepadIsConnected(uint32 gamepad, OSGamepadType* type)
    asm("_Z21OS_GamepadIsConnectedjP13OSGamepadType"); // 0x31D6D8
float OS_GamepadAxis(uint32 gamepad, uint32 axis)
    asm("_Z14OS_GamepadAxisjj"); // 0x31D754
int32 LIB_GamepadState(int32 gamepad, int32 button)
    asm("_Z16LIB_GamepadStateii"); // 0x3271CC

// Subclass constructors (external, not yet reversed), called the
// way the original does: operator new(size) then C1(this, name).
// Joystick subclasses are 0x28 bytes, CHIDKeyboardPC is 0x988
// (TERAMATI from the allocation sizes in CheckForInputChange).
using HIDCtor = void* (*)(void* mem, const char* name);
void* CHIDKeyboardPC_Ctor(void* mem, const char* name)
    asm("_ZN14CHIDKeyboardPCC1EPKc"); // 0x351620
void* CHIDJoystickXbox360_Ctor(void* mem, const char* name)
    asm("_ZN19CHIDJoystickXbox360C1EPKc"); // 0x34B140
void* CHIDJoystickAmazon_Ctor(void* mem, const char* name)
    asm("_ZN18CHIDJoystickAmazonC1EPKc"); // 0x347F08
void* CHIDJoystickMogaPocket_Ctor(void* mem, const char* name)
    asm("_ZN22CHIDJoystickMogaPocketC1EPKc"); // 0x349B8C
void* CHIDJoystickMogaPro_Ctor(void* mem, const char* name)
    asm("_ZN19CHIDJoystickMogaProC1EPKc"); // 0x34A100
void* CHIDJoystickPS3_Ctor(void* mem, const char* name)
    asm("_ZN15CHIDJoystickPS3C1EPKc"); // 0x34A920
void* CHIDJoystickIOSExtended_Ctor(void* mem, const char* name)
    asm("_ZN23CHIDJoystickIOSExtendedC1EPKc"); // 0x348F98
void* CHIDJoystickIOSSimple_Ctor(void* mem, const char* name)
    asm("_ZN21CHIDJoystickIOSSimpleC1EPKc"); // 0x349674
void* CHIDJoystickAndroidTV_Ctor(void* mem, const char* name)
    asm("_ZN21CHIDJoystickAndroidTVC1EPKc"); // 0x3486FC

namespace {

CHID* NewKeyboardPC() {
    return static_cast<CHID*>(CHIDKeyboardPC_Ctor(
        ::operator new(0x988), "ButtonsKeyboard"));
}
CHID* NewJoystick(HIDCtor ctor, const char* name) {
    return static_cast<CHID*>(ctor(::operator new(0x28), name));
}

// OSArray<MappingPair>::Add as inlined in the CHID ctor
// (TERAMATI): Reserve(numEntries + 1) growing to
// (needed * 4) / 3 + 3, then append a whole-struct copy.
void MappingPairsAdd(const MappingPair& pair) {
    OSArray<MappingPair>& pairs = CHID::m_MappingPairs;
    uint32 needed = pairs.numEntries + 1;
    if (pairs.numAlloced < needed) {
        uint32 newAlloced = (needed * 4) / 3 + 3;
        MappingPair* newData = static_cast<MappingPair*>(
            std::malloc(newAlloced * sizeof(MappingPair)));
        if (pairs.dataPtr) {
            std::memcpy(newData, pairs.dataPtr,
                        pairs.numEntries * sizeof(MappingPair));
            std::free(pairs.dataPtr);
        }
        pairs.numAlloced = newAlloced;
        pairs.dataPtr = newData;
    }
    pairs.dataPtr[pairs.numEntries++] = pair;
}

void DeleteInstance(int32 index) {
    delete CHID::m_pInstance[index];
    CHID::m_pInstance[index] = nullptr;
}

} // namespace

CHID* CHID::m_pInstance[4];
int32 CHID::m_nDeadFrames;
OSArray<MappingPair> CHID::m_MappingPairs;
int32 CHID::currentInstanceIndex;
OSGamepadType CHID::m_GamepadType[4] = {
    static_cast<OSGamepadType>(-1), OSGT_Xbox360, OSGT_Xbox360,
    OSGT_Xbox360}; // {-1, 0, 0, 0} TERAMATI
bool CHID::bAllowKeyboardInstance = true;

// 0x342384. Resets the dead-frame counter and rebuilds the whole
// mapping-name table (numEntries = 0, capacity/data kept) on
// every construction (TERAMATI). Names extracted verbatim from
// .rodata in order; index == mapping value for all 109 entries.
CHID::CHID() {
    static const char* const kMappingNames[NUM_HID_MAPPINGS] = {
        "MAPPING_UNKNOWN",                "MAPPING_ATTACK",                 "MAPPING_SPRINT",
        "MAPPING_JUMP",                   "MAPPING_CROUCH",                 "MAPPING_ENTER_CAR",
        "MAPPING_BRAKE",                  "MAPPING_HANDBRAKE",              "MAPPING_ACCELERATE",
        "MAPPING_CAMERA_CLOSER",          "MAPPING_CAMERA_FARTHER",         "MAPPING_HORN",
        "MAPPING_RADIO_PREV_STATION",     "MAPPING_RADIO_NEXT_STATION",     "MAPPING_VITAL_STATS",
        "MAPPING_NEXT_WEAPON",            "MAPPING_PREV_WEAPON",            "MAPPING_RADAR",
        "MAPPING_PED_LOOK_BACK",          "MAPPING_VEHICLE_LOOK_LEFT",      "MAPPING_VEHICLE_LOOK_RIGHT",
        "MAPPING_VEHICLE_LOOK_BACK",      "MAPPING_MISSION_START_AND_CANCEL", "MAPPING_MISSION_START_AND_CANCEL_VIGILANTE",
        "MAPPING_VEHICLE_STEER_X",        "MAPPING_VEHICLE_STEER_Y",        "MAPPING_VEHICLE_STEER_LEFT",
        "MAPPING_VEHICLE_STEER_RIGHT",    "MAPPING_LOOK_X",                 "MAPPING_LOOK_Y",
        "MAPPING_PED_MOVE_X",             "MAPPING_PED_MOVE_Y",             "MAPPING_AUTO_HYDRAULICS",
        "MAPPING_SWAP_WEAPONS_AND_PURCHASE", "MAPPING_WEAPON_ZOOM_IN",         "MAPPING_WEAPON_ZOOM_OUT",
        "MAPPING_ENTER_AND_EXIT_TARGETING", "MAPPING_VEHICLE_BOMB",           "MAPPING_TURRET_LEFT",
        "MAPPING_TURRET_RIGHT",           "MAPPING_MAGNET",                 "MAPPING_SKIP_CUTSCENE",
        "MAPPING_GANG_RECRUIT",           "MAPPING_GANG_IGNORE",            "MAPPING_GANG_FOLLOW",
        "MAPPING_GANG_HOLD_POSITION",     "MAPPING_RHYTHM_UP",              "MAPPING_RHYTHM_DOWN",
        "MAPPING_RHYTHM_LEFT",            "MAPPING_RHYTHM_RIGHT",           "MAPPING_DROP_CRANE",
        "MAPPING_DROP_ITEM",              "MAPPING_PHONE",                  "MAPPING_NITRO",
        "MAPPING_CRANE_UP",               "MAPPING_CRANE_DOWN",             "MAPPING_ACCEPT",
        "MAPPING_CANCEL",                 "MAPPING_GRAB",                   "MAPPING_STINGER",
        "MAPPING_MENU_DOWN",              "MAPPING_MENU_UP",                "MAPPING_MENU_LEFT",
        "MAPPING_MENU_RIGHT",             "MAPPING_MENU_ACCEPT",            "MAPPING_MENU_BACK",
        "MAPPING_MENU_MAP",               "MAPPING_ARCADE_BUTTON",          "MAPPING_ARCADE_POWER_OFF",
        "MAPPING_ARCADE_RESET",           "MAPPING_ARCADE_JOYSTICK",        "MAPPING_GYM_ACTION",
        "MAPPING_GYM_EASIER_LEVEL",       "MAPPING_GYM_HARDER_LEVEL",       "MAPPING_BLACK_JACK_SPLIT",
        "MAPPING_BLACK_JACK_DOUBLE",      "MAPPING_BLACK_JACK_HIT",         "MAPPING_BLACK_JACK_STAND",
        "MAPPING_PLACE_BET",              "MAPPING_REMOVE_BET",             "MAPPING_NEXT_TARGET",
        "MAPPING_PREV_TARGET",            "MAPPING_WAYPOINT_BLIP",          "MAPPING_HELICOPTER_MAGNET_UP",
        "MAPPING_HELICOPTER_MAGNET_DOWN", "MAPPING_LOCK_HYDRAULICS",        "MAPPING_FLIGHT_ASCEND",
        "MAPPING_FLIGHT_DESCEND",         "MAPPING_FLIGHT_PRIMARY_ATTACK",  "MAPPING_FLIGHT_SECONDARY_ATTACK",
        "MAPPING_FLIGHT_ALT_LEFT",        "MAPPING_FLIGHT_ALT_RIGHT",       "MAPPING_FLIGHT_ALT_UP",
        "MAPPING_FLIGHT_ALT_DOWN",        "MAPPING_BASKETBALL_SHOOT",       "MAPPING_BUNNY_HOP",
        "MAPPING_MAP_ZOOM_IN",            "MAPPING_MAP_ZOOM_OUT",           "HID_MAPPING_ALT_ATTACK",
        "HID_MAPPING_BLOCK",              "HID_MAPPING_TAKE_COVER_LEFT",    "HID_MAPPING_TAKE_COVER_RIGHT",
        "HID_MAPPING_TOGGLE_LANDING_GEAR", "HID_MAPPING_KISS",               "MAPPING_DANCING_UP",
        "MAPPING_DANCING_DOWN",           "MAPPING_DANCING_LEFT",           "MAPPING_DANCING_RIGHT",
        "MAPPING_REPLAY",
    };
    m_nDeadFrames = 0;
    m_MappingPairs.numEntries = 0;
    for (int32 i = 0; i < NUM_HID_MAPPINGS; i++) {
        MappingPairsAdd(MappingPair(static_cast<HIDMapping>(i),
                                    kMappingNames[i]));
    }
}

// 0x347374 (D2/D1; D0 trap quirk noted in HID.h, not kept).
CHID::~CHID() = default;

// Default virtual implementations (0x347328..0x347370): no-ops,
// false, nullptr, and weight 1.0f (TERAMATI).
void CHID::InternalCacheAnalogValues(uint32) {}
void CHID::InternalDrawHelpIcon(const char*, HIDMapping, float,
                                float, float, int32, bool) {}
CSprite2d* CHID::InternalGetHelpSprite(const char*, HIDMapping,
                                       CVector2D*, CVector2D*) {
    return nullptr;
}
bool CHID::InternalIsReleasedPositive(HIDMapping) { return false; }
bool CHID::InternalIsReleasedNegative(HIDMapping) { return false; }
bool CHID::InternalIsPressedPositive(HIDMapping) { return false; }
bool CHID::InternalIsPressedNegative(HIDMapping) { return false; }
bool CHID::InternalMappingIsAnalog(HIDMapping) { return false; }
float CHID::InternalGetMappingWeight(HIDMapping) { return 1.0f; }
void CHID::InternalFlushQueuedText() {}
void CHID::InternalRemoveQueuedText() {}
void CHID::InternalUpdate() {}

// 0x346688. Returns the table index of the first case-insensitive
// name match, 0 when there is none (TERAMATI quirk).
HIDMapping CHID::GetMappingByName(const char* name) {
    for (uint32 i = 0; i < m_MappingPairs.numEntries; i++) {
        if (strcasecmp(name, m_MappingPairs.dataPtr[i].m_szMapping) == 0)
            return static_cast<HIDMapping>(i);
    }
    return HID_MAPPING_UNKNOWN;
}

// 0x3466F0 / 0x34672C: no dead-frame check.
bool CHID::Implements(HIDMapping mapping) {
    CHID* instance = GetInstance();
    return instance && instance->InternalImplements(mapping);
}
bool CHID::Replaces(HIDMapping mapping) {
    CHID* instance = GetInstance();
    return instance && instance->InternalReplaces(mapping);
}

// Pressed/released family: false while m_nDeadFrames > 0, and
// false with no instance (TERAMATI).
bool CHID::IsDoubleTapped(HIDMapping mapping) { // 0x346768
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsDoubleTapped(mapping);
}
bool CHID::IsJustPressed(HIDMapping mapping) { // 0x346800
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsJustPressed(mapping);
}
bool CHID::IsPressed(HIDMapping mapping, float* value) { // 0x34684C
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsPressed(mapping, value);
}
bool CHID::IsReleased(HIDMapping mapping) { // 0x3468A0
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsReleased(mapping);
}
bool CHID::IsReleasedPositive(HIDMapping mapping) { // 0x346928
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsReleasedPositive(mapping);
}
bool CHID::IsReleasedNegative(HIDMapping mapping) { // 0x346974
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsReleasedNegative(mapping);
}
bool CHID::IsPressedPositive(HIDMapping mapping) { // 0x3469C0
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsPressedPositive(mapping);
}
bool CHID::IsPressedNegative(HIDMapping mapping) { // 0x346A0C
    if (m_nDeadFrames > 0)
        return false;
    CHID* instance = GetInstance();
    return instance && instance->InternalIsPressedNegative(mapping);
}

// 0x346A58: no dead-frame check.
bool CHID::MappingIsAnalog(HIDMapping mapping) {
    CHID* instance = GetInstance();
    return instance && instance->InternalMappingIsAnalog(mapping);
}

// 0x3468EC: 1.0f with no instance, no dead-frame check.
float CHID::GetMappingWeight(HIDMapping mapping) {
    CHID* instance = GetInstance();
    return instance ? instance->InternalGetMappingWeight(mapping)
                    : 1.0f;
}

// 0x3472C8: returns 0 (TOUCH) with no instance (TERAMATI quirk).
HIDInputType CHID::GetInputType() {
    CHID* instance = GetInstance();
    return instance ? instance->InternalGetInputType()
                    : HID_INPUT_TYPE_TOUCH;
}

// 0x346A94 / 0x346AE0 / 0x346B34 / 0x346B60: no dead-frame check.
void CHID::DrawHelpIcon(const char* name, HIDMapping mapping,
                        float x, float y, float z, int32 type,
                        bool flag) {
    CHID* instance = GetInstance();
    if (instance)
        instance->InternalDrawHelpIcon(name, mapping, x, y, z, type,
                                       flag);
}
CSprite2d* CHID::GetHelpSprite(const char* name, HIDMapping mapping,
                               CVector2D* pos, CVector2D* size) {
    CHID* instance = GetInstance();
    return instance
               ? instance->InternalGetHelpSprite(name, mapping, pos,
                                                 size)
               : nullptr;
}
void CHID::FlushQueuedText() {
    CHID* instance = GetInstance();
    if (instance)
        instance->InternalFlushQueuedText();
}
void CHID::RemoveQueuedText() {
    CHID* instance = GetInstance();
    if (instance)
        instance->InternalRemoveQueuedText();
}

// 0x3467B4.
bool CHID::Use360ClassicVitalStatsHack() { return false; }

// 0x3467BC: decrement dead frames (clamped at 0) even with no
// instance, then InternalUpdate (TERAMATI).
void CHID::Update() {
    m_nDeadFrames--;
    if (m_nDeadFrames < 0)
        m_nDeadFrames = 0;
    CHID* instance = GetInstance();
    if (instance)
        instance->InternalUpdate();
}

// 0x346B8C. Input-device hot-swap for the current instance plus
// the four gamepad slots. All branches/quirks TERAMATI from the
// disassembly; see inline notes.
void CHID::CheckForInputChange() {
    const int32 cur = currentInstanceIndex;

    // A non-touch instance with keyboard allowed dies (and the
    // whole check returns) when a secondary pointer's button 0
    // reports state 2.
    if (m_pInstance[cur] &&
        m_pInstance[cur]->InternalGetInputType() !=
            HID_INPUT_TYPE_TOUCH &&
        bAllowKeyboardInstance) {
        for (int32 i = 1; i < OS_PointerGetNumber(); i++) {
            if (LIB_PointerGetButton(i, 0) == 2) {
                DeleteInstance(cur);
                m_GamepadType[cur] = static_cast<OSGamepadType>(-1);
                return;
            }
        }
    }

    // Switch to a keyboard instance when any of the first four
    // pointers reports button state 2 with pointer type 1, unless
    // the current instance already is a keyboard.
    bool isKeyboard = m_pInstance[cur] &&
                      m_pInstance[cur]->InternalGetInputType() ==
                          HID_INPUT_TYPE_KEYBOARD;
    if (!isKeyboard && bAllowKeyboardInstance) {
        for (int32 i = 0; i < 4; i++) {
            if (LIB_PointerGetButton(i, 0) == 2 &&
                OS_PointerGetType(i) == 1) {
                DeleteInstance(cur);
                m_GamepadType[cur] = static_cast<OSGamepadType>(-1);
                m_pInstance[cur] = NewKeyboardPC();
                break;
            }
        }
    }

    // Any pressed key (of 100 scanned, no early exit) switches to
    // a keyboard instance, except keys 0, 1 and 26 which are
    // ignored, and keys 11/12 which additionally clear
    // bAllowKeyboardInstance — deleting the keyboard instance
    // outright when one is already active (TERAMATI quirk).
    for (int32 key = 0; key < 100; key++) {
        if (!LIB_KeyboardPressed(key))
            continue;
        if (key == 11 || key == 12) {
            m_GamepadType[cur] = static_cast<OSGamepadType>(-1);
            if (m_pInstance[cur] &&
                m_pInstance[cur]->InternalGetInputType() ==
                    HID_INPUT_TYPE_KEYBOARD) {
                DeleteInstance(cur);
            } else {
                DeleteInstance(cur);
                m_pInstance[cur] = NewKeyboardPC();
            }
            bAllowKeyboardInstance = false;
        } else if (key == 0 || key == 1 || key == 26) {
            continue;
        } else {
            if (m_pInstance[cur] &&
                m_pInstance[cur]->InternalGetInputType() ==
                    HID_INPUT_TYPE_KEYBOARD)
                continue;
            if (!bAllowKeyboardInstance)
                continue;
            DeleteInstance(cur);
            m_GamepadType[cur] = static_cast<OSGamepadType>(-1);
            m_pInstance[cur] = NewKeyboardPC();
        }
    }

    // Gamepad slots: create/replace the instance on activity,
    // drop it on disconnect, cache analog values every check.
    for (int32 i = 0; i < 4; i++) {
        OSGamepadType type = static_cast<OSGamepadType>(-1);
        if (OS_GamepadIsConnected(static_cast<uint32>(i), &type)) {
            if (!(m_pInstance[i] && type == m_GamepadType[i])) {
                bool active = false;
                for (uint32 axis = 0x40; axis <= 0x45; axis++) {
                    if (std::fabs(OS_GamepadAxis(
                            static_cast<uint32>(i), axis)) > 0.75f) {
                        active = true;
                        break;
                    }
                }
                // Button 0 is polled even when an axis already
                // fired (TERAMATI); states 2 and 3 count.
                for (int32 button = 0; button < 16; button++) {
                    int32 state = LIB_GamepadState(i, button);
                    if (active)
                        break;
                    if ((state | 1) == 3) {
                        active = true;
                        break;
                    }
                }
                if (active) {
                    DeleteInstance(i);
                    CHID* instance = nullptr;
                    switch (type) {
                    case OSGT_Xbox360:
                    case OSGT_Generic:
                    case OSGT_Nyko:
                        instance = NewJoystick(
                            CHIDJoystickXbox360_Ctor,
                            "ButtonsXbox360");
                        break;
                    case OSGT_Moga:
                        instance = NewJoystick(
                            CHIDJoystickMogaPocket_Ctor,
                            "ButtonsMogaPocket");
                        break;
                    case OSGT_MogaPro:
                        instance = NewJoystick(
                            CHIDJoystickMogaPro_Ctor,
                            "ButtonsMogaPro");
                        break;
                    case OSGT_PS3:
                        instance = NewJoystick(CHIDJoystickPS3_Ctor,
                                               "ButtonsPS3");
                        break;
                    case OSGT_IOSExtended:
                        // "ButtonsMoga" string is TERAMATI.
                        instance = NewJoystick(
                            CHIDJoystickIOSExtended_Ctor,
                            "ButtonsMoga");
                        break;
                    case OSGT_IOSSimple:
                        instance = NewJoystick(
                            CHIDJoystickIOSSimple_Ctor,
                            "ButtonsIOSSimple");
                        break;
                    case OSGT_AmazonRemote:
                    case OSGT_AmazonGamepad:
                        instance = NewJoystick(
                            CHIDJoystickAmazon_Ctor,
                            "ButtonsXbox360");
                        break;
                    case OSGT_AndroidTV:
                        instance = NewJoystick(
                            CHIDJoystickAndroidTV_Ctor,
                            "ButtonsXbox360");
                        break;
                    default:
                        // XperiaPlay/60beat/Gamestop/IOSMicro and
                        // out-of-range: no instance, type still
                        // stored below (TERAMATI).
                        break;
                    }
                    m_pInstance[i] = instance;
                    m_GamepadType[i] = type;
                }
            }
        } else if (m_pInstance[i]) {
            // Rechecked once; a still-disconnected slot with a
            // known type loses its instance and skips the analog
            // cache (TERAMATI).
            if (!OS_GamepadIsConnected(static_cast<uint32>(i),
                                       &type) &&
                m_GamepadType[i] !=
                    static_cast<OSGamepadType>(-1)) {
                DeleteInstance(i);
                m_GamepadType[i] = static_cast<OSGamepadType>(-1);
                continue;
            }
        } else {
            continue;
        }
        if (m_pInstance[i])
            m_pInstance[i]->InternalCacheAnalogValues(
                static_cast<uint32>(i));
    }
}
