// Host tests for CHIDJoystickXbox360Standard (reversed, not
// device-verified). Base CHID/CHIDJoystick are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDJoystickXbox360Standard.h"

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
WEAK bool CHID::InternalIsReleasedPositive(HIDMapping) {
    return false;
}
WEAK bool CHID::InternalIsReleasedNegative(HIDMapping) {
    return false;
}
WEAK bool CHID::InternalIsPressedPositive(HIDMapping) {
    return false;
}
WEAK bool CHID::InternalIsPressedNegative(HIDMapping) {
    return false;
}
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
WEAK bool CHIDJoystick::InternalImplements(HIDMapping) {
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
WEAK bool CHIDJoystick::InternalIsReleased(HIDMapping) {
    return false;
}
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
WEAK void CHIDJoystick::AddMapping(int32 buttonID,
                                   HIDMapping mapping) {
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

// ---- helpers -------------------------------------------------------
static void CheckCell(CHIDJoystickXbox360Standard& pad,
                      const char* name, HIDMapping mapping,
                      int32 col, int32 row) {
    CRect uv = pad.FindUVsFromMapping(name, mapping, false);
    CHECK(uv.left == col * 0.125f);
    CHECK(uv.top == (row + 1) * 0.125f);
    CHECK(uv.right == (col + 1) * 0.125f);
    CHECK(uv.bottom == row * 0.125f);
}

int main() {
    // Ctor: base, then exactly 100 mappings (TERAMATI order).
    CHIDJoystickXbox360Standard* pad =
        new CHIDJoystickXbox360Standard(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(pad->m_Mappings.numEntries == 100);
    const JoystickButtonMapping* e = pad->m_Mappings.dataPtr;
    CHECK(e[0].nButtonID == 0 && e[0].mapping == HID_MAPPING_SPRINT);
    CHECK(e[1].nButtonID == 69 &&
          e[1].mapping == HID_MAPPING_ACCELERATE);
    CHECK(e[6].nButtonID == 5 &&
          e[6].mapping == HID_MAPPING_CAMERA_CLOSER);
    CHECK(e[7].nButtonID == 5 &&
          e[7].mapping == HID_MAPPING_CAMERA_FARTHER);
    CHECK(e[30].nButtonID == 64 &&
          e[30].mapping == HID_MAPPING_VEHICLE_STEER_X);
    CHECK(e[99].nButtonID == 1 &&
          e[99].mapping == HID_MAPPING_DANCING_RIGHT);

    // FindUVsFromMapping on the default mappings.
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 1, 1); // button 1
    CheckCell(*pad, nullptr, HID_MAPPING_SPRINT, 0, 1); // button 0
    CheckCell(*pad, nullptr, HID_MAPPING_ACCELERATE, 1, 2); // 69
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_STEER_X, 0, 3);
    CheckCell(*pad, nullptr, HID_MAPPING_LOOK_X, 0, 4); // 66
    CheckCell(*pad, nullptr, HID_MAPPING_BRAKE, 0, 2);  // 68
    CheckCell(*pad, nullptr, HID_MAPPING_RHYTHM_UP, 0, 3); // 65
    // Duplicates: last matching entry wins (4 then 0).
    CheckCell(*pad, nullptr, HID_MAPPING_MENU_ACCEPT, 0, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_SKIP_CUTSCENE, 0, 1);
    CheckCell(*pad, nullptr, HID_MAPPING_UNKNOWN, 0, 0);

    // Every known button id's cell, one entry at a time.
    static const struct {
        int32 button, col, row;
    } kCells[] = {{0, 0, 1},  {1, 1, 1},  {2, 2, 1},  {3, 3, 1},
                  {4, 1, 0},  {5, 0, 0},  {6, 2, 2},  {7, 3, 2},
                  {8, 4, 3},  {9, 1, 3},  {10, 2, 3}, {11, 3, 3},
                  {12, 0, 5}, {13, 0, 6}, {64, 0, 3}, {65, 0, 3},
                  {66, 0, 4}, {67, 0, 4}, {68, 0, 2}, {69, 1, 2}};
    for (const auto& c : kCells) {
        pad->m_Mappings.numEntries = 0;
        pad->AddMapping(c.button, HID_MAPPING_ATTACK);
        CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, c.col, c.row);
    }

    // Unknown button ids never reset an earlier cell; the scan
    // does not break, and other mappings are ignored.
    pad->m_Mappings.numEntries = 0;
    pad->AddMapping(8, HID_MAPPING_ATTACK); // (4,3)
    pad->AddMapping(14, HID_MAPPING_ATTACK);
    pad->AddMapping(63, HID_MAPPING_ATTACK);
    pad->AddMapping(70, HID_MAPPING_ATTACK);
    pad->AddMapping(-1, HID_MAPPING_ATTACK);
    pad->AddMapping(2, HID_MAPPING_JUMP);
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 4, 3);
    pad->AddMapping(9, HID_MAPPING_ATTACK); // later valid wins
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 1, 3);
    // negated is ignored.
    CRect a = pad->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                      false);
    CRect b = pad->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                      true);
    CHECK(a.left == b.left && a.top == b.top &&
          a.right == b.right && a.bottom == b.bottom);

    // Name overrides (strstr, original test order), even with
    // no mappings at all.
    pad->m_Mappings.numEntries = 0;
    CheckCell(*pad, "widget_ped_move_left", HID_MAPPING_ATTACK, 2, 5);
    CheckCell(*pad, "widget_ped_move_right", HID_MAPPING_ATTACK, 3,
              5);
    CheckCell(*pad, "widget_vehicle_steer_left", HID_MAPPING_ATTACK,
              2, 5);
    CheckCell(*pad, "widget_vehicle_steer_right",
              HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*pad, "widget_ped_move_up", HID_MAPPING_ATTACK, 4, 5);
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK, 1,
              5);
    CheckCell(*pad, "xxwidget_ped_move_upyy", HID_MAPPING_ATTACK, 4,
              5); // substring, not equality
    CheckCell(*pad, "widget_ped_move_right widget_vehicle_steer_"
                    "left",
              HID_MAPPING_ATTACK, 3, 5); // ped_right tested first
    CheckCell(*pad, "widget_ped_move_down widget_ped_move_left",
              HID_MAPPING_ATTACK, 2, 5); // left tested before down
    CheckCell(*pad, "unrelated", HID_MAPPING_ATTACK, 0, 0);
    CheckCell(*pad, "", HID_MAPPING_ATTACK, 0, 0);
    // Name override beats the scanned cell.
    pad->AddMapping(8, HID_MAPPING_ATTACK);
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK, 1,
              5);
    CheckCell(*pad, "unrelated", HID_MAPPING_ATTACK, 4, 3);

    delete pad; // D0: base dtor + operator delete
    {
        CHIDJoystickXbox360Standard stackPad(nullptr);
        CHECK(stackPad.m_Mappings.numEntries == 100);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
