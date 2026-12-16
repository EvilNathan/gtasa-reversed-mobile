// Host tests for CHIDJoystickAndroidTV (reversed, not
// device-verified). Base CHID/CHIDJoystick are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDJoystickAndroidTV.h"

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

// ---- expected ctor table (button, mapping) -----------------------
// Numeric values read from the ctor disassembly.
static const int32 kExpected[99][2] = {
    {0,2},{69,8},{1,1},{2,3},{68,6},{3,5},
    {5,9},{5,10},{8,12},{9,13},{10,14},{6,16},
    {2,7},{7,15},{12,4},{12,11},{13,18},{4,17},
    {6,19},{7,20},{3,22},{13,23},{1,32},{68,33},
    {6,34},{7,35},{69,36},{10,37},{6,38},{7,39},
    {64,24},{65,25},{66,28},{67,29},{64,30},{65,31},
    {1,40},{4,41},{0,41},{10,42},{11,43},{8,44},
    {9,45},{65,46},{65,47},{64,48},{64,49},{1,50},
    {3,51},{68,52},{1,53},{2,54},{0,55},{0,56},
    {3,57},{0,58},{1,59},{9,60},{8,61},{10,62},
    {11,63},{4,64},{0,64},{1,65},{3,66},{0,67},
    {3,68},{64,70},{2,71},{10,72},{11,73},{7,74},
    {2,75},{0,76},{1,77},{1,78},{2,79},{6,81},
    {7,80},{0,82},{10,83},{11,84},{13,85},{1,88},
    {0,89},{0,94},{0,95},{6,96},{7,97},{0,98},
    {2,99},{6,100},{7,101},{12,102},{6,103},{3,104},
    {0,105},{2,106},{1,107},
};

static void CheckCell(CHIDJoystickAndroidTV& tv, const char* name,
                      HIDMapping mapping, int32 col, int32 row) {
    const float c = 0.125f;
    CRect uv = tv.FindUVsFromMapping(name, mapping, true);
    if (uv.left != col * c || uv.top != (row + 1) * c ||
        uv.right != (col + 1) * c || uv.bottom != row * c)
        std::printf("cell name=%s mapping=%d want (%d,%d) got "
                    "(%g,%g,%g,%g)\n",
                    name ? name : "(null)", mapping, col, row,
                    uv.left, uv.top, uv.right, uv.bottom);
    CHECK(uv.left == col * c);
    CHECK(uv.top == (row + 1) * c);
    CHECK(uv.right == (col + 1) * c);
    CHECK(uv.bottom == row * c);
}

int main() {
    // Ctor: base (name forwarded, only observable through the
    // weak stub), then the 99 default mappings in order.
    CHIDJoystickAndroidTV* tv = new CHIDJoystickAndroidTV(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(tv->m_Mappings.numEntries == 99);
    for (uint32 i = 0; i < 99 && i < tv->m_Mappings.numEntries;
         i++) {
        const JoystickButtonMapping& e = tv->m_Mappings.dataPtr[i];
        CHECK(e.nButtonID == kExpected[i][0]);
        CHECK(e.mapping == kExpected[i][1]);
    }
    CHECK(tv->InternalGetInputType() == HID_INPUT_TYPE_JOYPAD);

    // UV cells from the default table (null name: scan only).
    CheckCell(*tv, nullptr, HID_MAPPING_SPRINT, 0, 1);      // btn 0
    CheckCell(*tv, nullptr, HID_MAPPING_ATTACK, 1, 1);      // btn 1
    CheckCell(*tv, nullptr, HID_MAPPING_ACCELERATE, 1, 2);  // btn 69
    CheckCell(*tv, nullptr, HID_MAPPING_BRAKE, 0, 2);       // btn 68
    CheckCell(*tv, nullptr, HID_MAPPING_CAMERA_CLOSER, 0, 0); // btn 5: no cell
    CheckCell(*tv, nullptr, HID_MAPPING_RADAR, 0, 0);       // btn 4: no cell
    CheckCell(*tv, nullptr, HID_MAPPING_CROUCH, 0, 5);      // btn 12
    CheckCell(*tv, nullptr, HID_MAPPING_PED_LOOK_BACK, 0, 6); // btn 13
    CheckCell(*tv, nullptr, HID_MAPPING_VEHICLE_STEER_X, 0, 3); // 64
    CheckCell(*tv, nullptr, HID_MAPPING_MENU_ACCEPT, 0, 1); // 4 then 0: last
    CheckCell(*tv, nullptr, HID_MAPPING_MENU_BACK, 1, 1);   // btn 1
    CheckCell(*tv, nullptr, HID_MAPPING_FLIGHT_ASCEND, 0, 0); // absent
    CheckCell(*tv, nullptr, HID_MAPPING_UNKNOWN, 0, 0);     // absent

    // Name overrides (strstr, checked ped L/R, steer L/R, up,
    // down); partial overrides keep the scanned coordinate.
    CheckCell(*tv, "widget_ped_move_left", HID_MAPPING_ATTACK, 2, 5);
    CheckCell(*tv, "xwidget_ped_move_righty", HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*tv, "widget_vehicle_steer_left", HID_MAPPING_ATTACK, 2, 5);
    CheckCell(*tv, "widget_vehicle_steer_right", HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*tv, "widget_ped_move_up", HID_MAPPING_ATTACK, 4, 5);
    CheckCell(*tv, "widget_ped_move_down", HID_MAPPING_BRAKE, 0, 5);
    CheckCell(*tv, "widget_other", HID_MAPPING_BRAKE, 1, 2);
    CheckCell(*tv, "", HID_MAPPING_BRAKE, 1, 2);
    // Check order: ped right beats steer left; up beats down.
    CheckCell(*tv, "widget_vehicle_steer_left widget_ped_move_right",
              HID_MAPPING_ATTACK, 3, 5);
    CheckCell(*tv, "widget_ped_move_down widget_ped_move_up",
              HID_MAPPING_ATTACK, 4, 5);

    // Hand-built list: every button-id cell, last match wins,
    // cell-less ids never overwrite, negated ignored.
    static const int32 kCells[][3] = {
        {0,0,1},{1,1,1},{2,2,1},{3,3,1},{6,2,2},{7,3,2},
        {8,4,3},{9,1,3},{10,2,3},{11,3,3},{12,0,5},{13,0,6},
        {64,0,3},{65,0,3},{66,0,4},{67,0,4},{68,0,2},{69,1,2},
        {4,0,0},{5,0,0},{14,0,0},{63,0,0},{70,0,0},{-1,0,0},
    };
    for (const auto& cell : kCells) {
        tv->m_Mappings.numEntries = 0;
        tv->AddMapping(cell[0], HID_MAPPING_ATTACK);
        CheckCell(*tv, nullptr, HID_MAPPING_ATTACK, cell[1], cell[2]);
    }
    tv->m_Mappings.numEntries = 0;
    CheckCell(*tv, nullptr, HID_MAPPING_ATTACK, 0, 0); // empty
    CheckCell(*tv, "widget_ped_move_left", HID_MAPPING_ATTACK, 2, 5);
    CheckCell(*tv, "widget_ped_move_down", HID_MAPPING_ATTACK, 0, 5);
    CheckCell(*tv, "widget_other", HID_MAPPING_ATTACK, 1, 0);
    tv->AddMapping(1, HID_MAPPING_ATTACK);
    tv->AddMapping(2, HID_MAPPING_ATTACK);
    CheckCell(*tv, nullptr, HID_MAPPING_ATTACK, 2, 1); // last wins
    tv->AddMapping(4, HID_MAPPING_ATTACK);
    tv->AddMapping(70, HID_MAPPING_ATTACK);
    tv->AddMapping(3, HID_MAPPING_SPRINT);
    CheckCell(*tv, nullptr, HID_MAPPING_ATTACK, 2, 1); // no overwrite
    CRect a = tv->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                     false);
    CHIDJoystick* base = tv;
    CRect b = base->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                       true);
    CHECK(a.left == b.left && a.top == b.top &&
          a.right == b.right && a.bottom == b.bottom);

    delete tv; // D0: base dtor + operator delete
    {
        CHIDJoystickAndroidTV stackTv(nullptr);
        CHECK(stackTv.m_Mappings.numEntries == 99);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
