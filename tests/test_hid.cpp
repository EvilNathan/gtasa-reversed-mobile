// Host tests for CHID (reversed, not device-verified).
// External symbols (LIB_/OS_ input layer, HID subclass ctors) are
// stubbed here only, via the original mangled names.

#include "../source/game/HUD/HID.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- fake instance -------------------------------------------------
struct FakeHID : CHID {
    HIDInputType type;
    explicit FakeHID(HIDInputType t) : type(t) {}
    bool InternalImplements(HIDMapping) override { return true; }
    bool InternalReplaces(HIDMapping) override { return true; }
    bool InternalIsDoubleTapped(HIDMapping) override { return true; }
    bool InternalIsJustPressed(HIDMapping) override { return true; }
    bool InternalIsPressed(HIDMapping, float* v) override {
        if (v)
            *v = 0.5f;
        return true;
    }
    bool InternalIsReleased(HIDMapping) override { return true; }
    HIDInputType InternalGetInputType() override { return type; }
};

static int g_cacheCalls[4];
static int g_updateCalls;
struct CountingHID : FakeHID {
    explicit CountingHID(HIDInputType t) : FakeHID(t) {}
    void InternalCacheAnalogValues(uint32 i) override {
        g_cacheCalls[i]++;
    }
    void InternalUpdate() override { g_updateCalls++; }
    float InternalGetMappingWeight(HIDMapping) override {
        return 2.5f;
    }
};

// ---- stub state ----------------------------------------------------
static bool g_keyPressed[100];
static int g_numPointers;
static int g_pointerButton[8];
static int g_pointerType[8];
static bool g_gamepadConnected[4];
static OSGamepadType g_gamepadType[4];
static float g_gamepadAxis[4][0x46];
static int g_gamepadButton[4][16];
static int g_gamepadStateCalls;
static char g_lastCtorName[64];
static int g_ctorCalls;
static HIDInputType g_ctorInputType;

bool LIB_KeyboardPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
bool LIB_KeyboardPressed(int32 key) {
    return key >= 0 && key < 100 && g_keyPressed[key];
}
int32 LIB_PointerGetButton(int32 pointer, int32)
    asm("_Z20LIB_PointerGetButtonii");
int32 LIB_PointerGetButton(int32 pointer, int32) {
    return (pointer >= 0 && pointer < 8) ? g_pointerButton[pointer]
                                         : 0;
}
int32 OS_PointerGetNumber() asm("_Z19OS_PointerGetNumberv");
int32 OS_PointerGetNumber() { return g_numPointers; }
int32 OS_PointerGetType(int32 pointer) asm("_Z17OS_PointerGetTypei");
int32 OS_PointerGetType(int32 pointer) {
    return (pointer >= 0 && pointer < 8) ? g_pointerType[pointer]
                                         : 0;
}
bool OS_GamepadIsConnected(uint32 gamepad, OSGamepadType* type)
    asm("_Z21OS_GamepadIsConnectedjP13OSGamepadType");
bool OS_GamepadIsConnected(uint32 gamepad, OSGamepadType* type) {
    if (gamepad >= 4 || !g_gamepadConnected[gamepad])
        return false;
    *type = g_gamepadType[gamepad];
    return true;
}
float OS_GamepadAxis(uint32 gamepad, uint32 axis)
    asm("_Z14OS_GamepadAxisjj");
float OS_GamepadAxis(uint32 gamepad, uint32 axis) {
    return (gamepad < 4 && axis < 0x46) ? g_gamepadAxis[gamepad][axis]
                                        : 0.0f;
}
int32 LIB_GamepadState(int32 gamepad, int32 button)
    asm("_Z16LIB_GamepadStateii");
int32 LIB_GamepadState(int32 gamepad, int32 button) {
    g_gamepadStateCalls++;
    return (gamepad >= 0 && gamepad < 4 && button >= 0 &&
            button < 16)
               ? g_gamepadButton[gamepad][button]
               : 0;
}

// Subclass ctor stubs: placement-construct a CountingHID and
// record the buttons name the original passes.
static void* FakeCtor(void* mem, const char* name) {
    std::strncpy(g_lastCtorName, name, sizeof(g_lastCtorName) - 1);
    g_ctorCalls++;
    return new (mem) CountingHID(g_ctorInputType);
}
void* CHIDKeyboardPC_Ctor(void*, const char*)
    asm("_ZN14CHIDKeyboardPCC1EPKc");
void* CHIDKeyboardPC_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_KEYBOARD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickXbox360_Ctor(void*, const char*)
    asm("_ZN19CHIDJoystickXbox360C1EPKc");
void* CHIDJoystickXbox360_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickAmazon_Ctor(void*, const char*)
    asm("_ZN18CHIDJoystickAmazonC1EPKc");
void* CHIDJoystickAmazon_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickMogaPocket_Ctor(void*, const char*)
    asm("_ZN22CHIDJoystickMogaPocketC1EPKc");
void* CHIDJoystickMogaPocket_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickMogaPro_Ctor(void*, const char*)
    asm("_ZN19CHIDJoystickMogaProC1EPKc");
void* CHIDJoystickMogaPro_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickPS3_Ctor(void*, const char*)
    asm("_ZN15CHIDJoystickPS3C1EPKc");
void* CHIDJoystickPS3_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickIOSExtended_Ctor(void*, const char*)
    asm("_ZN23CHIDJoystickIOSExtendedC1EPKc");
void* CHIDJoystickIOSExtended_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickIOSSimple_Ctor(void*, const char*)
    asm("_ZN21CHIDJoystickIOSSimpleC1EPKc");
void* CHIDJoystickIOSSimple_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}
void* CHIDJoystickAndroidTV_Ctor(void*, const char*)
    asm("_ZN21CHIDJoystickAndroidTVC1EPKc");
void* CHIDJoystickAndroidTV_Ctor(void* mem, const char* name) {
    g_ctorInputType = HID_INPUT_TYPE_JOYPAD;
    return FakeCtor(mem, name);
}

static void ResetState() {
    for (int i = 0; i < 4; i++) {
        delete CHID::m_pInstance[i];
        CHID::m_pInstance[i] = nullptr;
        g_cacheCalls[i] = 0;
        g_gamepadConnected[i] = false;
        g_gamepadType[i] = OSGT_Xbox360;
    }
    CHID::m_GamepadType[0] = static_cast<OSGamepadType>(-1);
    CHID::m_GamepadType[1] = OSGT_Xbox360;
    CHID::m_GamepadType[2] = OSGT_Xbox360;
    CHID::m_GamepadType[3] = OSGT_Xbox360;
    CHID::currentInstanceIndex = 0;
    CHID::m_nDeadFrames = 0;
    CHID::bAllowKeyboardInstance = true;
    std::memset(g_keyPressed, 0, sizeof(g_keyPressed));
    std::memset(g_pointerButton, 0, sizeof(g_pointerButton));
    std::memset(g_pointerType, 0, sizeof(g_pointerType));
    std::memset(g_gamepadAxis, 0, sizeof(g_gamepadAxis));
    std::memset(g_gamepadButton, 0, sizeof(g_gamepadButton));
    g_numPointers = 0;
    g_gamepadStateCalls = 0;
    g_ctorCalls = 0;
    g_lastCtorName[0] = '\0';
    g_updateCalls = 0;
}

int main() {
    // Ctor builds the 109-entry mapping table.
    {
        CountingHID hid(HID_INPUT_TYPE_JOYPAD);
        CHECK(CHID::m_MappingPairs.numEntries == 109);
        CHECK(CHID::m_MappingPairs.numAlloced == 143);
        CHECK(std::strcmp(CHID::m_MappingPairs.dataPtr[0].m_szMapping,
                          "MAPPING_UNKNOWN") == 0);
        CHECK(CHID::m_MappingPairs.dataPtr[1].m_Mapping ==
              HID_MAPPING_ATTACK);
        CHECK(std::strcmp(
                  CHID::m_MappingPairs.dataPtr[98].m_szMapping,
                  "HID_MAPPING_ALT_ATTACK") == 0);
        CHECK(std::strcmp(
                  CHID::m_MappingPairs.dataPtr[108].m_szMapping,
                  "MAPPING_REPLAY") == 0);
        // Case-insensitive, index return, unknown -> 0.
        CHECK(CHID::GetMappingByName("mapping_sprint") ==
              HID_MAPPING_SPRINT);
        CHECK(CHID::GetMappingByName("HID_MAPPING_KISS") ==
              HID_MAPPING_KISS);
        CHECK(CHID::GetMappingByName("MAPPING_KISS") ==
              HID_MAPPING_UNKNOWN);
        CHECK(CHID::GetMappingByName("nope") ==
              HID_MAPPING_UNKNOWN);
        // Re-construction resets instead of appending.
        CHID::m_nDeadFrames = 7;
        CountingHID hid2(HID_INPUT_TYPE_TOUCH);
        CHECK(CHID::m_MappingPairs.numEntries == 109);
        CHECK(CHID::m_nDeadFrames == 0);
    }

    // Facade dispatch + dead-frame gating.
    ResetState();
    CHECK(CHID::GetInputType() == HID_INPUT_TYPE_TOUCH);
    CHECK(CHID::GetMappingWeight(HID_MAPPING_ATTACK) == 1.0f);
    CHECK(!CHID::Implements(HID_MAPPING_ATTACK));
    CHECK(!CHID::IsPressed(HID_MAPPING_ATTACK, nullptr));
    CHID::m_pInstance[0] = new CountingHID(HID_INPUT_TYPE_JOYPAD);
    CHECK(CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD);
    CHECK(CHID::Implements(HID_MAPPING_ATTACK));
    float value = 0.0f;
    CHECK(CHID::IsPressed(HID_MAPPING_ATTACK, &value));
    CHECK(value == 0.5f);
    CHECK(CHID::GetMappingWeight(HID_MAPPING_ATTACK) == 2.5f);
    CHID::SetDeadFrames(2);
    CHECK(!CHID::IsPressed(HID_MAPPING_ATTACK, nullptr));
    CHECK(!CHID::IsJustPressed(HID_MAPPING_ATTACK));
    CHECK(CHID::Implements(HID_MAPPING_ATTACK)); // not gated
    CHID::Update();                               // 2 -> 1
    CHECK(CHID::m_nDeadFrames == 1);
    CHECK(g_updateCalls == 1);
    CHID::Update();
    CHID::Update(); // clamps at 0
    CHECK(CHID::m_nDeadFrames == 0);
    CHECK(CHID::IsPressed(HID_MAPPING_ATTACK, nullptr));
    CHECK(!CHID::Use360ClassicVitalStatsHack());

    // Secondary pointer kills a non-touch instance, early return.
    ResetState();
    CHID::m_pInstance[0] = new CountingHID(HID_INPUT_TYPE_JOYPAD);
    CHID::m_GamepadType[0] = OSGT_Xbox360;
    g_numPointers = 2;
    g_pointerButton[1] = 2;
    g_keyPressed[50] = true; // must not be reached
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] == nullptr);
    CHECK(CHID::m_GamepadType[0] ==
          static_cast<OSGamepadType>(-1));
    CHECK(g_ctorCalls == 0);

    // Pointer type 1 + button state 2 creates a keyboard.
    ResetState();
    g_pointerButton[2] = 2;
    g_pointerType[2] = 1;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] != nullptr);
    CHECK(std::strcmp(g_lastCtorName, "ButtonsKeyboard") == 0);
    CHECK(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD);

    // Ordinary key creates a keyboard; keys 0/1/26 are ignored.
    ResetState();
    g_keyPressed[0] = g_keyPressed[1] = g_keyPressed[26] = true;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] == nullptr);
    g_keyPressed[50] = true;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] != nullptr);
    CHECK(CHID::bAllowKeyboardInstance);

    // Key 11 with a keyboard instance deletes it, disallows more.
    ResetState();
    CHID::m_pInstance[0] = new CountingHID(HID_INPUT_TYPE_KEYBOARD);
    g_keyPressed[11] = true;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] == nullptr);
    CHECK(!CHID::bAllowKeyboardInstance);
    // Key 12 with no instance creates one and disallows more.
    ResetState();
    g_keyPressed[12] = true;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] != nullptr);
    CHECK(!CHID::bAllowKeyboardInstance);

    // Gamepad: axis activity creates the right subclass, caches.
    ResetState();
    g_gamepadConnected[1] = true;
    g_gamepadType[1] = OSGT_PS3;
    g_gamepadAxis[1][0x42] = -0.9f;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[1] != nullptr);
    CHECK(std::strcmp(g_lastCtorName, "ButtonsPS3") == 0);
    CHECK(CHID::m_GamepadType[1] == OSGT_PS3);
    CHECK(g_cacheCalls[1] == 1);
    CHECK(g_gamepadStateCalls == 1); // button 0 still polled
    // Same type connected: no recreate, cache again.
    int ctorCalls = g_ctorCalls;
    CHID::CheckForInputChange();
    CHECK(g_ctorCalls == ctorCalls);
    CHECK(g_cacheCalls[1] == 2);
    // Disconnect: instance dropped, type -1, no cache.
    g_gamepadConnected[1] = false;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[1] == nullptr);
    CHECK(CHID::m_GamepadType[1] ==
          static_cast<OSGamepadType>(-1));
    CHECK(g_cacheCalls[1] == 2);

    // Button state 2 activates; inactive pad creates nothing.
    ResetState();
    g_gamepadConnected[0] = true;
    g_gamepadType[0] = OSGT_MogaPro;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] == nullptr);
    g_gamepadButton[0][5] = 2;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[0] != nullptr);
    CHECK(std::strcmp(g_lastCtorName, "ButtonsMogaPro") == 0);

    // Unsupported type: no instance, but the type is stored.
    ResetState();
    g_gamepadConnected[3] = true;
    g_gamepadType[3] = OSGT_XperiaPlay;
    g_gamepadAxis[3][0x40] = 1.0f;
    CHID::CheckForInputChange();
    CHECK(CHID::m_pInstance[3] == nullptr);
    CHECK(CHID::m_GamepadType[3] == OSGT_XperiaPlay);

    ResetState();
    if (failures == 0)
        std::printf("test_hid: all checks passed\n");
    return failures ? 1 : 0;
}
