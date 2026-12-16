// Host tests for CHIDJoystickAmazon (reversed, not
// device-verified). Base CHID/CHIDJoystick are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDJoystickAmazon.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define WEAK __attribute__((weak))

// ---- weak stubs: already-reversed base classes -------------------
static int g_baseCtorCalls;
static const char* g_baseName;

WEAK CHID::CHID() {}
WEAK CHID::~CHID() {}
WEAK void CHID::InternalCacheAnalogValues(uint32) {}
WEAK void CHID::InternalDrawHelpIcon(const char*, HIDMapping, float,
                                     float, float, int32, bool) {}
WEAK CSprite2d* CHID::InternalGetHelpSprite(const char*, HIDMapping,
                                            CVector2D*, CVector2D*) {
    return nullptr;
}
WEAK bool CHID::InternalIsReleasedPositive(HIDMapping) { return false; }
WEAK bool CHID::InternalIsReleasedNegative(HIDMapping) { return false; }
WEAK bool CHID::InternalIsPressedPositive(HIDMapping) { return false; }
WEAK bool CHID::InternalIsPressedNegative(HIDMapping) { return false; }
WEAK bool CHID::InternalMappingIsAnalog(HIDMapping) { return false; }
WEAK float CHID::InternalGetMappingWeight(HIDMapping) { return 1.0f; }
WEAK void CHID::InternalUpdate() {}
WEAK void CHID::InternalFlushQueuedText() {}
WEAK void CHID::InternalRemoveQueuedText() {}

WEAK bool CHIDJoystick::m_bInstanceEverCreated;
WEAK CHIDJoystick::CHIDJoystick(const char* name)
    : m_Mappings{0, 0, nullptr}, m_bContextButtonActive(false) {
    m_Sprite.m_pTexture = nullptr;
    g_baseCtorCalls++;
    g_baseName = name;
}
WEAK CHIDJoystick::~CHIDJoystick() {
    std::free(m_Mappings.dataPtr);
    m_Mappings.dataPtr = nullptr;
    m_Mappings.numEntries = 0;
    m_Mappings.numAlloced = 0;
}
WEAK bool CHIDJoystick::InternalImplements(HIDMapping) { return false; }
WEAK bool CHIDJoystick::InternalReplaces(HIDMapping) { return false; }
WEAK bool CHIDJoystick::InternalIsDoubleTapped(HIDMapping) {
    return false;
}
WEAK bool CHIDJoystick::InternalIsJustPressed(HIDMapping) {
    return false;
}
WEAK bool CHIDJoystick::InternalIsPressed(HIDMapping, float*) {
    return false;
}
WEAK bool CHIDJoystick::InternalIsReleased(HIDMapping) { return false; }
WEAK HIDInputType CHIDJoystick::InternalGetInputType() {
    return HID_INPUT_TYPE_JOYPAD;
}
WEAK void CHIDJoystick::InternalCacheAnalogValues(uint32) {}
WEAK void CHIDJoystick::InternalDrawHelpIcon(const char*, HIDMapping,
                                             float, float, float,
                                             int32, bool) {}
WEAK CSprite2d* CHIDJoystick::InternalGetHelpSprite(const char*,
                                                    HIDMapping,
                                                    CVector2D*,
                                                    CVector2D*) {
    return nullptr;
}
WEAK bool CHIDJoystick::InternalIsReleasedPositive(HIDMapping) {
    return false;
}
WEAK bool CHIDJoystick::InternalIsReleasedNegative(HIDMapping) {
    return false;
}
WEAK bool CHIDJoystick::InternalIsPressedPositive(HIDMapping) {
    return false;
}
WEAK bool CHIDJoystick::InternalIsPressedNegative(HIDMapping) {
    return false;
}
WEAK bool CHIDJoystick::InternalMappingIsAnalog(HIDMapping) {
    return false;
}
WEAK void CHIDJoystick::InternalUpdate() {}
WEAK void CHIDJoystick::AddMapping(int32 buttonID, HIDMapping mapping) {
    if (m_Mappings.numAlloced < m_Mappings.numEntries + 1) {
        uint32 alloc = m_Mappings.numAlloced
                           ? m_Mappings.numAlloced * 2
                           : 16;
        JoystickButtonMapping* data =
            static_cast<JoystickButtonMapping*>(
                std::malloc(alloc * sizeof(*data)));
        if (m_Mappings.dataPtr) {
            std::memcpy(data, m_Mappings.dataPtr,
                        m_Mappings.numEntries * sizeof(*data));
            std::free(m_Mappings.dataPtr);
        }
        m_Mappings.numAlloced = alloc;
        m_Mappings.dataPtr = data;
    }
    JoystickButtonMapping& e =
        m_Mappings.dataPtr[m_Mappings.numEntries++];
    e.nButtonID = buttonID;
    e.mapping = mapping;
    e.bAnalogPressedThisFrame = false;
    e.bAnalogReleasedThisFrame = false;
    e.fLastAnalogValue = 0.0f;
    e.fLastReleaseTime = 0.0f;
}
WEAK int32 CHIDJoystick::GetButtonID(HIDMapping) { return -1; }
WEAK bool CHIDJoystick::MappingHasButtonID(int32) { return false; }

// ---- expected default table (buttonID, mapping) ------------------
// Numeric values read from the ctor disassembly.
static const int32 kExpected[88][2] = {
    {0,2},{0,8},{1,1},{2,3},
    {2,6},{3,5},{13,9},{13,10},
    {8,12},{9,13},{6,14},{68,16},
    {7,7},{69,15},{12,4},{12,11},
    {4,17},{68,19},{69,20},{3,22},
    {13,23},{1,32},{6,33},{68,34},
    {69,35},{7,36},{10,37},{68,38},
    {69,39},{64,24},{65,25},{66,28},
    {67,29},{64,30},{65,31},{1,40},
    {4,41},{0,41},{10,42},{11,43},
    {8,44},{9,45},{65,46},{65,47},
    {64,48},{64,49},{1,50},{3,51},
    {6,52},{1,53},{2,54},{0,55},
    {0,56},{3,57},{7,58},{1,59},
    {9,60},{8,61},{10,62},{11,63},
    {4,64},{0,64},{1,65},{3,66},
    {0,67},{3,68},{64,70},{0,71},
    {10,72},{11,73},{7,74},{2,75},
    {0,76},{1,77},{1,78},{2,79},
    {0,82},{8,83},{9,84},{13,85},
    {7,88},{1,89},{1,94},{6,96},
    {7,97},{6,100},{7,101},{6,103},
};

static void CheckCell(CHIDJoystickAmazon& pad, const char* name,
                      HIDMapping mapping, bool negated, int32 col,
                      int32 row) {
    const float c = 0.125f;
    CRect uv = pad.FindUVsFromMapping(name, mapping, negated);
    CHECK(uv.left == col * c);
    CHECK(uv.top == (row + 1) * c);
    CHECK(uv.right == (col + 1) * c);
    CHECK(uv.bottom == row * c);
}

int main() {
    // Ctor: base name forwarded, 88 default mappings.
    CHIDJoystickAmazon* pad = new CHIDJoystickAmazon(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(pad->m_Mappings.numEntries == 88);
    for (uint32 i = 0; i < 88 && i < pad->m_Mappings.numEntries;
         i++) {
        const JoystickButtonMapping& e = pad->m_Mappings.dataPtr[i];
        CHECK(e.nButtonID == kExpected[i][0]);
        CHECK(e.mapping == kExpected[i][1]);
    }
    CHECK(pad->InternalGetInputType() == HID_INPUT_TYPE_JOYPAD);
    CHECK(!pad->m_bContextButtonActive);

    // UV cells from the default table (null name: scan only).
    CheckCell(*pad, nullptr, HID_MAPPING_SPRINT, false, 0, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, false, 1, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_ENTER_CAR, false, 3, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_RADAR, false, 1, 0);
    CheckCell(*pad, nullptr, HID_MAPPING_RADIO_PREV_STATION, false,
              4, 3);
    CheckCell(*pad, nullptr, HID_MAPPING_RADIO_NEXT_STATION, false,
              1, 3);
    CheckCell(*pad, nullptr, HID_MAPPING_CROUCH, false, 0, 5);
    CheckCell(*pad, nullptr, HID_MAPPING_CAMERA_CLOSER, false, 0, 6);
    CheckCell(*pad, nullptr, HID_MAPPING_PREV_WEAPON, false, 0, 2);
    CheckCell(*pad, nullptr, HID_MAPPING_NEXT_WEAPON, false, 1, 2);
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_STEER_X, false,
              0, 3);
    CheckCell(*pad, nullptr, HID_MAPPING_LOOK_X, false, 0, 4);
    // Duplicates: the later entry wins the scan.
    CheckCell(*pad, nullptr, HID_MAPPING_SKIP_CUTSCENE, false, 0, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_MENU_ACCEPT, false, 0, 1);
    // Absent mapping and negated flag: default cell, flag ignored.
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_LOOK_BACK, true,
              0, 0);
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, true, 1, 1);

    // Widget names override the scanned cell (substring match).
    CheckCell(*pad, "widget_ped_move_left", HID_MAPPING_ATTACK,
              false, 2, 5);
    CheckCell(*pad, "xx_widget_ped_move_right_yy",
              HID_MAPPING_ATTACK, false, 3, 5);
    CheckCell(*pad, "widget_vehicle_steer_left",
              HID_MAPPING_ATTACK, false, 2, 5);
    CheckCell(*pad, "widget_vehicle_steer_right",
              HID_MAPPING_ATTACK, false, 3, 5);
    CheckCell(*pad, "widget_ped_move_up", HID_MAPPING_ATTACK,
              false, 4, 5);
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK,
              false, 1, 5);
    // Fixed check order beats position in the string.
    CheckCell(*pad, "widget_ped_move_right widget_ped_move_left",
              HID_MAPPING_ATTACK, false, 2, 5);
    // Non-matching name leaves the scanned cell untouched.
    CheckCell(*pad, "widget_ped_move", HID_MAPPING_ATTACK, false,
              1, 1);
    CheckCell(*pad, "", HID_MAPPING_ATTACK, false, 1, 1);

    // Hand-built list quirks.
    pad->m_Mappings.numEntries = 0;
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, false, 0, 0);
    // Name override still runs on an empty list.
    CheckCell(*pad, "widget_ped_move_up", HID_MAPPING_ATTACK,
              false, 4, 5);
    pad->AddMapping(6, HID_MAPPING_ATTACK);
    pad->AddMapping(7, HID_MAPPING_ATTACK);
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, false, 3, 2);
    // Unrecognised ids never update, even as the last match.
    pad->AddMapping(5, HID_MAPPING_ATTACK);
    pad->AddMapping(14, HID_MAPPING_ATTACK);
    pad->AddMapping(63, HID_MAPPING_ATTACK);
    pad->AddMapping(70, HID_MAPPING_ATTACK);
    pad->AddMapping(-1, HID_MAPPING_ATTACK);
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, false, 3, 2);
    pad->AddMapping(10, HID_MAPPING_SPRINT);
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, false, 3, 2);
    CheckCell(*pad, nullptr, HID_MAPPING_SPRINT, false, 2, 3);

    // Virtual dispatch through the base.
    CHIDJoystick* base = pad;
    CRect uv = base->FindUVsFromMapping(nullptr, HID_MAPPING_SPRINT,
                                        false);
    CHECK(uv.left == 0.25f && uv.bottom == 0.375f);

    delete pad; // D0: base dtor + operator delete
    {
        CHIDJoystickAmazon stackPad(nullptr);
        CHECK(stackPad.m_Mappings.numEntries == 88);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
