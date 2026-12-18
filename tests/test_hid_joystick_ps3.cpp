// Host tests for CHIDJoystickPS3 (reversed, not
// device-verified). Base CHID/CHIDJoystick are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDJoystickPS3.h"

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
    m_bInstanceEverCreated = true;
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

// ---- expected default table (button, mapping) --------------------
// Numeric values read from the ctor disassembly.
static const int32 kExpected[90][2] = {
    {0,2},{0,8},{1,1},{2,3},{2,6},{3,5},{5,9},{5,10},{8,12},
    {9,13},{6,14},{68,16},{7,7},{69,15},{12,4},{12,11},{13,18},
    {4,17},{68,19},{69,20},{3,22},{13,23},{1,32},{6,33},{68,34},
    {69,35},{7,36},{10,37},{68,38},{69,39},{64,24},{65,25},
    {66,28},{67,29},{64,30},{65,31},{1,40},{4,41},{0,41},
    {10,42},{11,43},{8,44},{9,45},{65,46},{65,47},{64,48},
    {64,49},{1,50},{3,51},{6,52},{1,53},{2,54},{0,55},{0,56},
    {3,57},{7,58},{1,59},{9,60},{8,61},{10,62},{11,63},{4,64},
    {0,64},{1,65},{5,66},{0,67},{5,69},{3,68},{64,70},{0,71},
    {10,72},{11,73},{7,74},{2,75},{0,76},{1,77},{1,78},{2,79},
    {0,82},{8,83},{9,84},{13,85},{7,88},{1,89},{1,94},{6,96},
    {7,97},{6,100},{7,101},{6,103},
};

static void CheckCell(CHIDJoystickPS3& ps3, const char* name,
                      HIDMapping mapping, int32 col, int32 row) {
    const float c = 0.125f;
    CRect uv = ps3.FindUVsFromMapping(name, mapping, true);
    CHECK(uv.left == col * c);
    CHECK(uv.top == (row + 1) * c);
    CHECK(uv.right == (col + 1) * c);
    CHECK(uv.bottom == row * c);
}

int main() {
    // Ctor: base (name forwarded, only observable through the
    // weak stub) plus the 90 default mappings.
    CHIDJoystickPS3* ps3 = new CHIDJoystickPS3(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(CHIDJoystick::m_bInstanceEverCreated);
    CHECK(ps3->m_Mappings.numEntries == 90);
    for (uint32 i = 0; i < 90 && i < ps3->m_Mappings.numEntries;
         i++) {
        const JoystickButtonMapping& e = ps3->m_Mappings.dataPtr[i];
        CHECK(e.nButtonID == kExpected[i][0]);
        CHECK(e.mapping == kExpected[i][1]);
        CHECK(!e.bAnalogPressedThisFrame);
        CHECK(!e.bAnalogReleasedThisFrame);
        CHECK(e.fLastAnalogValue == 0.0f);
        CHECK(e.fLastReleaseTime == 0.0f);
    }
    CHECK(ps3->InternalGetInputType() == HID_INPUT_TYPE_JOYPAD);
    CHECK(!ps3->m_bContextButtonActive);

    // UV cells from the default table (null name: no override).
    CheckCell(*ps3, nullptr, HID_MAPPING_ATTACK, 1, 1);   // button 1
    CheckCell(*ps3, nullptr, HID_MAPPING_SPRINT, 0, 1);   // button 0
    CheckCell(*ps3, nullptr, HID_MAPPING_ENTER_CAR, 3, 1);
    CheckCell(*ps3, nullptr, HID_MAPPING_CAMERA_CLOSER, 0, 0);
    CheckCell(*ps3, nullptr, HID_MAPPING_RADAR, 1, 0);    // button 4
    CheckCell(*ps3, nullptr, HID_MAPPING_HANDBRAKE, 3, 2);
    CheckCell(*ps3, nullptr, HID_MAPPING_PREV_WEAPON, 0, 2);  // 68
    CheckCell(*ps3, nullptr, HID_MAPPING_NEXT_WEAPON, 1, 2);  // 69
    CheckCell(*ps3, nullptr, HID_MAPPING_CROUCH, 0, 5);   // button 12
    CheckCell(*ps3, nullptr, HID_MAPPING_PED_LOOK_BACK, 0, 6); // 13
    CheckCell(*ps3, nullptr, HID_MAPPING_VEHICLE_STEER_X, 0, 3); // 64
    CheckCell(*ps3, nullptr, HID_MAPPING_LOOK_X, 0, 4);   // button 66
    CheckCell(*ps3, nullptr, HID_MAPPING_KISS, 2, 2);     // button 6
    // Duplicates: the last entry wins.
    CheckCell(*ps3, nullptr, HID_MAPPING_SKIP_CUTSCENE, 0, 1);
    CheckCell(*ps3, nullptr, HID_MAPPING_MENU_ACCEPT, 0, 1);
    // Unmapped mapping: default cell.
    CheckCell(*ps3, nullptr, HID_MAPPING_UNKNOWN, 0, 0);
    CheckCell(*ps3, nullptr, HID_MAPPING_DANCING_UP, 0, 0);

    // Name override (strstr, substring anywhere) and the
    // unmatched-name col++ quirk.
    CheckCell(*ps3, "widget_ped_move_left", HID_MAPPING_ATTACK, 2, 5);
    CheckCell(*ps3, "widget_ped_move_right", HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*ps3, "widget_vehicle_steer_left", HID_MAPPING_ATTACK,
              2, 5);
    CheckCell(*ps3, "widget_vehicle_steer_right", HID_MAPPING_ATTACK,
              3, 5);
    CheckCell(*ps3, "widget_ped_move_up", HID_MAPPING_ATTACK, 4, 5);
    CheckCell(*ps3, "xxwidget_ped_move_downyy", HID_MAPPING_ATTACK,
              1, 5);
    // First check in the chain wins, not the grouped side.
    CheckCell(*ps3, "widget_vehicle_steer_left widget_ped_move_right",
              HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*ps3, "widget_ped_move_down widget_ped_move_left",
              HID_MAPPING_ATTACK, 2, 5);
    // Unmatched non-null name (even empty): col + 1, row kept.
    CheckCell(*ps3, "x", HID_MAPPING_ATTACK, 1, 1);
    CheckCell(*ps3, "", HID_MAPPING_ATTACK, 1, 1);
    CheckCell(*ps3, "widget_ped_move", HID_MAPPING_UNKNOWN, 0, 0);

    // negated is ignored; virtual dispatch through the base.
    CHIDJoystick* base = ps3;
    CRect a = ps3->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                      false);
    CRect b = base->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                       true);
    CHECK(a.left == b.left && a.top == b.top &&
          a.right == b.right && a.bottom == b.bottom);

    // FindUVs quirks on a hand-built list.
    ps3->m_Mappings.numEntries = 0;
    CheckCell(*ps3, nullptr, HID_MAPPING_ATTACK, 0, 0); // empty
    CheckCell(*ps3, "x", HID_MAPPING_ATTACK, 0, 0); // non-match keeps cell
    CheckCell(*ps3, "widget_ped_move_up", HID_MAPPING_ATTACK, 4, 5);
    ps3->AddMapping(8, HID_MAPPING_ATTACK);
    CheckCell(*ps3, nullptr, HID_MAPPING_ATTACK, 4, 3);
    ps3->AddMapping(9, HID_MAPPING_ATTACK);
    CheckCell(*ps3, nullptr, HID_MAPPING_ATTACK, 1, 3); // last wins
    ps3->AddMapping(14, HID_MAPPING_ATTACK);  // no cell: no update
    ps3->AddMapping(63, HID_MAPPING_ATTACK);
    ps3->AddMapping(70, HID_MAPPING_ATTACK);  // above 69
    ps3->AddMapping(-1, HID_MAPPING_ATTACK);  // negative
    CheckCell(*ps3, nullptr, HID_MAPPING_ATTACK, 1, 3);
    ps3->AddMapping(5, HID_MAPPING_SPRINT);   // other mapping
    CheckCell(*ps3, nullptr, HID_MAPPING_ATTACK, 1, 3);
    CheckCell(*ps3, nullptr, HID_MAPPING_SPRINT, 0, 0);
    ps3->AddMapping(65, HID_MAPPING_SPRINT);
    CheckCell(*ps3, nullptr, HID_MAPPING_SPRINT, 0, 3);
    ps3->AddMapping(67, HID_MAPPING_SPRINT);
    CheckCell(*ps3, nullptr, HID_MAPPING_SPRINT, 0, 4);

    delete ps3; // D0: base dtor + operator delete
    {
        CHIDJoystickPS3 stackPs3(nullptr);
        CHECK(stackPs3.m_Mappings.numEntries == 90);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
