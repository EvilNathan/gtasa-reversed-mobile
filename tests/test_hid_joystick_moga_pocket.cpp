// Host tests for CHIDJoystickMogaPocket (reversed, not
// device-verified). Base CHID/CHIDJoystick are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDJoystickMogaPocket.h"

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
static const int32 kExpected[66][2] = {
    {0,2},{7,8},{1,1},{2,3},{6,6},{3,5},{5,9},{5,10},
    {2,7},{4,17},{3,22},{1,32},{6,33},{2,34},{0,35},{7,36},
    {0,37},{64,24},{65,25},{66,28},{67,29},{64,30},{65,31},{1,40},
    {4,41},{0,41},{65,46},{65,47},{64,48},{64,49},{1,50},{3,51},
    {6,52},{1,53},{2,54},{0,55},{0,56},{3,57},{1,59},{4,64},
    {0,64},{1,65},{5,66},{0,67},{5,69},{3,68},{64,70},{0,71},
    {6,72},{7,73},{7,74},{2,75},{0,76},{1,77},{1,78},{2,79},
    {0,82},{9,85},{0,88},{1,89},{1,94},{6,96},{7,97},{6,100},
    {7,101},{6,103},
};

static void CheckCell(CHIDJoystickMogaPocket& pad, const char* name,
                      HIDMapping mapping, int32 col, int32 row) {
    const float c = 0.25f;
    CRect uv = pad.FindUVsFromMapping(name, mapping, true);
    CHECK(uv.left == col * c);
    CHECK(uv.top == (row + 1) * c);
    CHECK(uv.right == (col + 1) * c);
    CHECK(uv.bottom == row * c);
}

int main() {
    // Ctor: base, then the 66 default mappings in order.
    CHIDJoystickMogaPocket* pad = new CHIDJoystickMogaPocket(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(pad->m_Mappings.numEntries == 66);
    for (uint32 i = 0; i < 66 && i < pad->m_Mappings.numEntries;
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
    CheckCell(*pad, nullptr, HID_MAPPING_SPRINT, 0, 1);    // id 0
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 1, 1);    // id 1
    CheckCell(*pad, nullptr, HID_MAPPING_JUMP, 2, 1);      // id 2
    CheckCell(*pad, nullptr, HID_MAPPING_ENTER_CAR, 3, 1); // id 3
    CheckCell(*pad, nullptr, HID_MAPPING_RADAR, 1, 0);     // id 4
    CheckCell(*pad, nullptr, HID_MAPPING_CAMERA_CLOSER, 0, 0); // 5
    CheckCell(*pad, nullptr, HID_MAPPING_BRAKE, 0, 2);     // id 6
    CheckCell(*pad, nullptr, HID_MAPPING_ACCELERATE, 1, 2); // id 7
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_STEER_X, 2, 0); // 64
    CheckCell(*pad, nullptr, HID_MAPPING_VEHICLE_STEER_Y, 2, 0); // 65
    CheckCell(*pad, nullptr, HID_MAPPING_LOOK_X, 3, 0);    // 66
    CheckCell(*pad, nullptr, HID_MAPPING_LOOK_Y, 3, 0);    // 67
    // SKIP_CUTSCENE is id 4 then id 0: the later entry wins.
    CheckCell(*pad, nullptr, HID_MAPPING_SKIP_CUTSCENE, 0, 1);
    // MENU_ACCEPT is id 4 then id 0.
    CheckCell(*pad, nullptr, HID_MAPPING_MENU_ACCEPT, 0, 1);
    // Quirk: id 9 has no cell, so LOCK_HYDRAULICS stays (0, 0).
    CheckCell(*pad, nullptr, HID_MAPPING_LOCK_HYDRAULICS, 0, 0);
    CheckCell(*pad, nullptr, HID_MAPPING_UNKNOWN, 0, 0); // no match
    // name is ignored entirely (no widget override here).
    CheckCell(*pad, "widget_ped_move_left", HID_MAPPING_ATTACK, 1, 1);
    CheckCell(*pad, "widget_ped_move_down", HID_MAPPING_ATTACK, 1, 1);
    CheckCell(*pad, "", HID_MAPPING_ATTACK, 1, 1);

    // Hand-built list: scan quirks.
    pad->m_Mappings.numEntries = 0;
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 0, 0); // empty
    pad->AddMapping(7, HID_MAPPING_ATTACK);
    pad->AddMapping(8, HID_MAPPING_ATTACK);   // 8..63: no update
    pad->AddMapping(63, HID_MAPPING_ATTACK);  // no update
    pad->AddMapping(68, HID_MAPPING_ATTACK);  // above 67: no update
    pad->AddMapping(-1, HID_MAPPING_ATTACK);  // negative: no update
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 1, 2);
    pad->AddMapping(5, HID_MAPPING_SPRINT);   // other mapping ignored
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 1, 2);
    pad->AddMapping(66, HID_MAPPING_ATTACK);  // last valid wins
    CheckCell(*pad, nullptr, HID_MAPPING_ATTACK, 3, 0);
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
        CHIDJoystickMogaPocket stackPad(nullptr);
        CHECK(stackPad.m_Mappings.numEntries == 66);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
