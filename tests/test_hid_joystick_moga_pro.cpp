// Host tests for CHIDJoystickMogaPro (reversed, not
// device-verified). Base CHID/CHIDJoystick are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDJoystickMogaPro.h"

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
WEAK void CHID::InternalFlushQueuedText() {}
WEAK void CHID::InternalRemoveQueuedText() {}
WEAK void CHID::InternalUpdate() {}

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
WEAK bool CHIDJoystick::InternalImplements(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].mapping == mapping)
            return true;
    return false;
}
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
WEAK int32 CHIDJoystick::GetButtonID(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].mapping == mapping)
            return m_Mappings.dataPtr[i].nButtonID;
    return -1;
}
WEAK bool CHIDJoystick::MappingHasButtonID(int32 buttonID) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].nButtonID == buttonID)
            return true;
    return false;
}

// ---- expected default table (button id, mapping) -----------------
// Numeric values read from the ctor disassembly.
static const int32 kExpected[90][2] = {
    {0,2},{0,8},{1,1},{2,3},{2,6},{3,5},{5,9},{5,10},
    {8,12},{9,13},{6,14},{68,16},{7,7},{69,15},{12,4},
    {12,11},{13,18},{4,17},{68,19},{69,20},{3,22},{13,23},
    {1,32},{6,33},{68,34},{69,35},{7,36},{10,37},{68,38},
    {69,39},{64,24},{65,25},{66,28},{67,29},{64,30},{65,31},
    {1,40},{4,41},{0,41},{10,42},{11,43},{8,44},{9,45},
    {65,46},{65,47},{64,48},{64,49},{1,50},{3,51},{6,52},
    {1,53},{2,54},{0,55},{0,56},{3,57},{7,58},{1,59},
    {9,60},{8,61},{10,62},{11,63},{4,64},{0,64},{1,65},
    {5,66},{0,67},{5,69},{3,68},{64,70},{0,71},{10,72},
    {11,73},{7,74},{2,75},{0,76},{1,77},{1,78},{2,79},
    {0,82},{8,83},{9,84},{13,85},{7,88},{1,89},{1,94},
    {6,96},{7,97},{6,100},{7,101},{6,103},
};

static void CheckCell(CHIDJoystickMogaPro& pad, const char* name,
                      HIDMapping mapping, int32 col, int32 row) {
    const float c = 0.125f;
    CRect uv = pad.FindUVsFromMapping(name, mapping, true);
    CHECK(uv.left == col * c);
    CHECK(uv.top == (row + 1) * c);
    CHECK(uv.right == (col + 1) * c);
    CHECK(uv.bottom == row * c);
}

int main() {
    // Ctor: base, then the 90 default mappings in order.
    CHIDJoystickMogaPro* pad = new CHIDJoystickMogaPro(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(pad->m_Mappings.numEntries == 90);
    for (uint32 i = 0; i < 90 && i < pad->m_Mappings.numEntries;
         i++) {
        const JoystickButtonMapping& e = pad->m_Mappings.dataPtr[i];
        CHECK(e.nButtonID == kExpected[i][0]);
        CHECK(e.mapping == kExpected[i][1]);
        CHECK(!e.bAnalogPressedThisFrame);
        CHECK(!e.bAnalogReleasedThisFrame);
        CHECK(e.fLastAnalogValue == 0.0f);
        CHECK(e.fLastReleaseTime == 0.0f);
    }
    CHECK(!pad->m_bContextButtonActive);
    CHECK(pad->InternalGetInputType() == HID_INPUT_TYPE_JOYPAD);
    CHECK(pad->GetButtonID(HID_MAPPING_ATTACK) == 1);
    CHECK(pad->GetButtonID(HID_MAPPING_UNKNOWN) == -1);

    // UV cells from the default table (last match wins).
    CheckCell(*pad, nullptr, HID_MAPPING_SPRINT, 0, 1);   // id 0
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 1, 1);   // id 1
    CheckCell(*pad, nullptr, HID_MAPPING_JUMP, 2, 1);     // id 2
    CheckCell(*pad, nullptr, HID_MAPPING_ENTER_CAR, 3, 1); // id 3
    CheckCell(*pad, nullptr, HID_MAPPING_RADAR, 1, 0);    // id 4
    CheckCell(*pad, nullptr, HID_MAPPING_CAMERA_CLOSER, 0, 0); // 5
    CheckCell(*pad, nullptr, HID_MAPPING_VITAL_STATS, 2, 2);   // 6
    CheckCell(*pad, nullptr, HID_MAPPING_HANDBRAKE, 3, 2);     // 7
    CheckCell(*pad, nullptr, HID_MAPPING_RADIO_PREV_STATION, 4, 3); // 8
    CheckCell(*pad, nullptr, HID_MAPPING_RADIO_NEXT_STATION, 1, 3); // 9
    CheckCell(*pad, nullptr, HID_MAPPING_GANG_RECRUIT, 2, 3);  // 10
    CheckCell(*pad, nullptr, HID_MAPPING_GANG_IGNORE, 3, 3);   // 11
    CheckCell(*pad, nullptr, HID_MAPPING_CROUCH, 0, 5);        // 12
    CheckCell(*pad, nullptr, HID_MAPPING_PED_LOOK_BACK, 0, 6); // 13
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_STEER_X, 0, 3); // 64
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_STEER_Y, 0, 3); // 65
    CheckCell(*pad, nullptr, HID_MAPPING_LOOK_X, 0, 4);          // 66
    CheckCell(*pad, nullptr, HID_MAPPING_LOOK_Y, 0, 4);          // 67
    CheckCell(*pad, nullptr, HID_MAPPING_PREV_WEAPON, 0, 2);     // 68
    CheckCell(*pad, nullptr, HID_MAPPING_NEXT_WEAPON, 1, 2);     // 69
    // SKIP_CUTSCENE is id 4 then id 0: the later entry wins.
    CheckCell(*pad, nullptr, HID_MAPPING_SKIP_CUTSCENE, 0, 1);
    // MENU_ACCEPT is id 4 then id 0.
    CheckCell(*pad, nullptr, HID_MAPPING_MENU_ACCEPT, 0, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_UNKNOWN, 0, 0); // no match

    // Widget-name overrides beat the scanned cell.
    CheckCell(*pad, "widget_ped_move_left", HID_MAPPING_ATTACK, 2, 5);
    CheckCell(*pad, "widget_ped_move_right", HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*pad, "widget_vehicle_steer_left", HID_MAPPING_ATTACK,
              2, 5);
    CheckCell(*pad, "widget_vehicle_steer_right", HID_MAPPING_ATTACK,
              3, 5);
    CheckCell(*pad, "widget_ped_move_up", HID_MAPPING_ATTACK, 4, 5);
    // Substring match, and ped_move_right is tested before
    // vehicle_steer_left.
    CheckCell(*pad, "xxwidget_ped_move_leftyy", HID_MAPPING_ATTACK,
              2, 5);
    CheckCell(*pad,
              "widget_vehicle_steer_left+widget_ped_move_right",
              HID_MAPPING_ATTACK, 3, 5);
    // Down keeps the scanned column (ATTACK scanned col 1);
    // an unmatched name keeps the scanned row (row 1).
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK, 1, 5);
    CheckCell(*pad, "something_else", HID_MAPPING_ATTACK, 1, 1);
    CheckCell(*pad, "", HID_MAPPING_CROUCH, 1, 5); // row 5 kept

    // Hand-built list: scan quirks.
    pad->m_Mappings.numEntries = 0;
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 0, 0); // empty
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK, 0, 5);
    CheckCell(*pad, "nope", HID_MAPPING_ATTACK, 1, 0);
    pad->AddMapping(8, HID_MAPPING_ATTACK);
    pad->AddMapping(20, HID_MAPPING_ATTACK);  // 14..63: no update
    pad->AddMapping(70, HID_MAPPING_ATTACK);  // above 69: no update
    pad->AddMapping(-1, HID_MAPPING_ATTACK);  // negative: no update
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 4, 3);
    pad->AddMapping(5, HID_MAPPING_SPRINT);   // other mapping ignored
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 4, 3);
    pad->AddMapping(13, HID_MAPPING_ATTACK);  // last valid wins
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 0, 6);
    // Down/unmatched keep scanned col/row respectively.
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK, 0, 5);
    CheckCell(*pad, "nope", HID_MAPPING_ATTACK, 1, 6);
    // negated is ignored; virtual dispatch agrees.
    CHIDJoystick* base = pad;
    CRect a = pad->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                      false);
    CRect b = base->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                       true);
    CHECK(a.left == b.left && a.top == b.top &&
          a.right == b.right && a.bottom == b.bottom);

    delete pad; // D0: base dtor + operator delete
    {
        CHIDJoystickMogaPro stackPad(nullptr);
        CHECK(stackPad.m_Mappings.numEntries == 90);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
