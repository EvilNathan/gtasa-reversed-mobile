// Host tests for CHIDJoystick (reversed, not device-verified).
// Symbols already reversed elsewhere (CHID, CSprite2d, CRGBA,
// CTouchInterface) are stubbed weak here so the real objects
// win at integration; the LIB_/OS_ input layer is stubbed too.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/HUD/HIDJoystick.h"

#include <cstdio>
#include <cstring>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- stub state ----------------------------------------------------
static int32 g_padState[4][32];
static int32 g_lastPadInstance = -1;
static float g_axis[32];
static std::vector<float> g_axisQueue;
static int g_axisCalls;
static double g_time;
static int32 g_deviceInfo = 1;
static int32 g_keyboardDown;
static OSKeyboardKey g_lastKey;
static int g_spriteCtorCalls, g_spriteDtorCalls;
static char g_textureName[64];
static int g_loadDbCalls, g_unloadDbCalls;
static int g_drawCalls;
static CRect g_drawRect;
static float g_drawUV[8];
static uint8 g_drawColour[4];

// ---- weak stubs for already-reversed symbols -----------------------
#pragma weak _ZN4CHIDC2Ev
#pragma weak _ZN4CHIDD2Ev
#pragma weak _ZN4CHIDD1Ev
#pragma weak _ZN4CHIDD0Ev
#pragma weak _ZN4CHID25InternalCacheAnalogValuesEj
#pragma weak _ZN4CHID20InternalDrawHelpIconEPKc10HIDMappingfffib
#pragma weak _ZN4CHID21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_
#pragma weak _ZN4CHID24InternalIsReleasedPositiveE10HIDMapping
#pragma weak _ZN4CHID24InternalIsReleasedNegativeE10HIDMapping
#pragma weak _ZN4CHID23InternalIsPressedPositiveE10HIDMapping
#pragma weak _ZN4CHID23InternalIsPressedNegativeE10HIDMapping
#pragma weak _ZN4CHID21InternalMappingIsAnalogE10HIDMapping
#pragma weak _ZN4CHID24InternalGetMappingWeightE10HIDMapping
#pragma weak _ZN4CHID23InternalFlushQueuedTextEv
#pragma weak _ZN4CHID24InternalRemoveQueuedTextEv
#pragma weak _ZN4CHID14InternalUpdateEv
#pragma weak _ZN5CRGBAC1Ehhhh
#pragma weak _ZN5CRGBAC2Ehhhh
#pragma weak _ZN5CRGBAD1Ev
#pragma weak _ZN5CRGBAD2Ev
#pragma weak _ZN15CTouchInterface13LoadTextureDBEv
#pragma weak _ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime
#pragma weak _Z16LIB_GamepadStateii
#pragma weak _Z14OS_GamepadAxisjj
#pragma weak _Z15OS_TimeAccuratev
#pragma weak _Z16OS_GetDeviceInfoi
#pragma weak _Z18LIB_KeyboardIsDown13OSKeyboardKey
int32 CHID::currentInstanceIndex __attribute__((weak));

CHID::CHID() {}
CHID::~CHID() {}
void CHID::InternalCacheAnalogValues(uint32) {}
void CHID::InternalDrawHelpIcon(const char*, HIDMapping, float,
                                float, float, int32, bool) {}
CSprite2d* CHID::InternalGetHelpSprite(const char*, HIDMapping,
                                       CVector2D*, CVector2D*) {
    return nullptr;
}
bool CHID::InternalIsReleasedPositive(HIDMapping) {
    return false;
}
bool CHID::InternalIsReleasedNegative(HIDMapping) {
    return false;
}
bool CHID::InternalIsPressedPositive(HIDMapping) {
    return false;
}
bool CHID::InternalIsPressedNegative(HIDMapping) {
    return false;
}
bool CHID::InternalMappingIsAnalog(HIDMapping) {
    return false;
}
float CHID::InternalGetMappingWeight(HIDMapping) {
    return 1.0f;
}
void CHID::InternalFlushQueuedText() {}
void CHID::InternalRemoveQueuedText() {}
void CHID::InternalUpdate() {}

// CSprite2d (Renderer/Sprite2d.cpp, reversed)
__attribute__((weak)) void StubSpriteCtor(CSprite2d* self)
    asm("_ZN9CSprite2dC1Ev");
void StubSpriteCtor(CSprite2d* self) {
    self->m_pTexture = nullptr;
    g_spriteCtorCalls++;
}
__attribute__((weak)) void StubSpriteDtor(CSprite2d*)
    asm("_ZN9CSprite2dD1Ev");
void StubSpriteDtor(CSprite2d*) { g_spriteDtorCalls++; }
__attribute__((weak)) void StubSpriteSetTexture(CSprite2d* self,
                                                char* name)
    asm("_ZN9CSprite2d10SetTextureEPc");
void StubSpriteSetTexture(CSprite2d* self, char* name) {
    std::strncpy(g_textureName, name, sizeof(g_textureName) - 1);
    self->m_pTexture = g_textureName;
}
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8, uint8, uint8, uint8);
    ~CRGBA();
};
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}
__attribute__((weak)) void StubSpriteDraw(CSprite2d*,
                                          const CRect&,
                                          const CRGBA&, float,
                                          float, float, float,
                                          float, float, float,
                                          float)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
void StubSpriteDraw(CSprite2d*, const CRect& rect,
                    const CRGBA& colour, float u1, float v1,
                    float u2, float v2, float u3, float v3,
                    float u4, float v4) {
    g_drawCalls++;
    g_drawRect = rect;
    g_drawColour[0] = colour.r;
    g_drawColour[1] = colour.g;
    g_drawColour[2] = colour.b;
    g_drawColour[3] = colour.a;
    g_drawUV[0] = u1; g_drawUV[1] = v1; g_drawUV[2] = u2;
    g_drawUV[3] = v2; g_drawUV[4] = u3; g_drawUV[5] = v3;
    g_drawUV[6] = u4; g_drawUV[7] = v4;
}

// CCheat / CTouchInterface (external / reversed)
class CCheat {
public:
    static bool m_bShowMappings;
};
bool CCheat::m_bShowMappings __attribute__((weak));
struct TextureDatabaseRuntime;
class CTouchInterface {
public:
    static TextureDatabaseRuntime* LoadTextureDB();
    static void UnloadTextureDB(TextureDatabaseRuntime*);
};
TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() {
    g_loadDbCalls++;
    return nullptr;
}
void CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*) {
    g_unloadDbCalls++;
}

// LIB_/OS_ input layer (external, not reversed)
int32 LIB_GamepadState(int32 gamepad, int32 button) {
    g_lastPadInstance = gamepad;
    if (gamepad < 0 || gamepad > 3 || button < 0 || button > 31)
        return 0;
    return g_padState[gamepad][button];
}
float OS_GamepadAxis(uint32, uint32 axis) {
    g_axisCalls++;
    if (!g_axisQueue.empty()) {
        float v = g_axisQueue.front();
        g_axisQueue.erase(g_axisQueue.begin());
        return v;
    }
    return axis < 32 ? g_axis[axis] : 0.0f;
}
double OS_TimeAccurate() { return g_time; }
int32 OS_GetDeviceInfo(int32) { return g_deviceInfo; }
int32 LIB_KeyboardIsDown(OSKeyboardKey key) {
    g_lastKey = key;
    return g_keyboardDown;
}

// ---- test subclass -------------------------------------------------
struct TestJoystick : CHIDJoystick {
    CRect uv{0.1f, 0.2f, 0.3f, 0.4f};
    int findCalls = 0;
    bool lastNegated = false;
    explicit TestJoystick(const char* name) : CHIDJoystick(name) {}
    CRect FindUVsFromMapping(const char*, HIDMapping, bool negated)
        override {
        findCalls++;
        lastNegated = negated;
        return uv;
    }
};

int main() {
    CHID::currentInstanceIndex = 2;
    CHIDJoystick::m_bInstanceEverCreated = false;
    CHECK(!CHIDJoystick::InstanceEverCreated());

    {
        TestJoystick joy(nullptr);
        CHECK(CHIDJoystick::InstanceEverCreated());
        CHECK(g_spriteCtorCalls == 1);
        CHECK(g_loadDbCalls == 0);
        CHECK(joy.m_Sprite.m_pTexture == nullptr);
        CHECK(!joy.m_bContextButtonActive);
        CHECK(joy.m_Mappings.numEntries == 0);
        CHECK(joy.InternalGetInputType() ==
              HID_INPUT_TYPE_JOYPAD);
        joy.InternalUpdate(); // empty, must not crash
        CHECK(joy.GetButtonID(HID_MAPPING_ATTACK) == -1);
        CHECK(!joy.InternalImplements(HID_MAPPING_ATTACK));

        // DrawHelpIcon without texture: no draw, no UV lookup.
        joy.InternalDrawHelpIcon("x", HID_MAPPING_ATTACK, 1, 2, 3,
                                 255, false);
        CHECK(g_drawCalls == 0 && joy.findCalls == 0);

        // AddMapping growth (needed*4)/3+3 and zeroed fields.
        joy.AddMapping(3, HID_MAPPING_ATTACK);
        CHECK(joy.m_Mappings.numAlloced == 4);
        CHECK(joy.m_Mappings.dataPtr[0].nButtonID == 3);
        CHECK(!joy.m_Mappings.dataPtr[0].bAnalogPressedThisFrame);
        CHECK(joy.m_Mappings.dataPtr[0].fLastAnalogValue == 0.0f);
        joy.AddMapping(16, HID_MAPPING_VEHICLE_STEER_X);
        joy.AddMapping(4, HID_MAPPING_ENTER_CAR);
        joy.AddMapping(5, HID_MAPPING_JUMP);
        joy.AddMapping(17, HID_MAPPING_ATTACK);
        CHECK(joy.m_Mappings.numAlloced == 9);
        CHECK(joy.m_Mappings.numEntries == 5);
        CHECK(joy.GetButtonID(HID_MAPPING_ATTACK) == 3);
        CHECK(joy.MappingHasButtonID(17));
        CHECK(!joy.MappingHasButtonID(9));
        CHECK(joy.InternalImplements(HID_MAPPING_JUMP));
        CHECK(joy.InternalMappingIsAnalog(HID_MAPPING_ATTACK));
        CHECK(!joy.InternalMappingIsAnalog(HID_MAPPING_JUMP));

        // Replaces: fixed false set, else Implements.
        CHECK(joy.InternalReplaces(HID_MAPPING_ATTACK));
        CHECK(!joy.InternalReplaces(HID_MAPPING_RADAR));
        CHECK(!joy.InternalReplaces(
            HID_MAPPING_HELICOPTER_MAGNET_DOWN));
        CHECK(!joy.InternalReplaces(HID_MAPPING_SPRINT));
        CCheat::m_bShowMappings = true;
        CHECK(!joy.InternalReplaces(HID_MAPPING_ATTACK));
        CCheat::m_bShowMappings = false;

        // CacheAnalogValues: digital released stamps the time,
        // pressed does not; instance argument is passed through.
        g_time = 10.0;
        g_padState[1][3] = 0;
        g_padState[1][4] = 3;
        joy.m_Mappings.dataPtr[2].fLastReleaseTime = 1.0f;
        joy.InternalCacheAnalogValues(1);
        CHECK(g_lastPadInstance == 1);
        CHECK(joy.m_Mappings.dataPtr[0].fLastReleaseTime ==
              10.0f);
        CHECK(joy.m_Mappings.dataPtr[2].fLastReleaseTime ==
              1.0f);

        // Analog crossing down: release flag + time, axis
        // re-read for the final store.
        JoystickButtonMapping& steer = joy.m_Mappings.dataPtr[1];
        steer.fLastAnalogValue = 0.8f;
        g_axisQueue = {0.2f, 0.25f};
        g_axisCalls = 0;
        g_time = 11.0;
        joy.InternalCacheAnalogValues(1);
        CHECK(steer.bAnalogReleasedThisFrame);
        CHECK(!steer.bAnalogPressedThisFrame);
        CHECK(steer.fLastReleaseTime == 11.0f);
        CHECK(steer.fLastAnalogValue == 0.25f);
        CHECK(g_axisCalls >= 2); // steer + attack analog entry

        // Crossing up, then == 0.5 crosses neither way.
        steer.fLastAnalogValue = 0.2f;
        g_axis[16] = 0.9f;
        joy.InternalCacheAnalogValues(1);
        CHECK(steer.bAnalogPressedThisFrame);
        CHECK(!steer.bAnalogReleasedThisFrame);
        CHECK(steer.fLastAnalogValue == 0.9f);
        steer.fLastAnalogValue = 0.5f;
        g_axis[16] = 0.5f;
        g_time = 12.0;
        joy.InternalCacheAnalogValues(1);
        CHECK(!steer.bAnalogPressedThisFrame);
        CHECK(!steer.bAnalogReleasedThisFrame);
        CHECK(steer.fLastReleaseTime == 11.0f);

        // DoubleTap: digital released within 0.33 of the
        // cached release time (currentInstanceIndex is used).
        joy.m_Mappings.dataPtr[0].fLastReleaseTime = 9.9f;
        g_time = 10.0;
        g_padState[2][3] = 0;
        CHECK(joy.InternalIsDoubleTapped(HID_MAPPING_ATTACK));
        CHECK(g_lastPadInstance == 2);
        g_time = 10.5;
        CHECK(!joy.InternalIsDoubleTapped(HID_MAPPING_ATTACK));
        g_time = 10.0;
        g_padState[2][3] = 3;
        CHECK(!joy.InternalIsDoubleTapped(HID_MAPPING_ATTACK));

        // JustPressed: state == 2 exactly; analog first match
        // decides even when its flag is false.
        g_padState[2][3] = 2;
        CHECK(joy.InternalIsJustPressed(HID_MAPPING_ATTACK));
        g_padState[2][3] = 3;
        joy.m_Mappings.dataPtr[4].bAnalogPressedThisFrame = true;
        CHECK(joy.InternalIsJustPressed(HID_MAPPING_ATTACK));
        joy.m_Mappings.dataPtr[4].bAnalogPressedThisFrame = false;
        CHECK(!joy.InternalIsJustPressed(HID_MAPPING_ATTACK));

        // IsPressed digital: value 1/0, (state|1)==3.
        float value = -1.0f;
        g_padState[2][3] = 3;
        CHECK(joy.InternalIsPressed(HID_MAPPING_ATTACK, &value));
        CHECK(value == 1.0f);
        g_padState[2][3] = 0;
        g_axis[17] = 0.05f; // analog match then decides
        CHECK(!joy.InternalIsPressed(HID_MAPPING_ATTACK, &value));
        CHECK(value == 0.05f);
        // Analog re-read: *value gets the first read, the
        // result the second.
        g_axisQueue = {0.05f, 0.9f};
        CHECK(joy.InternalIsPressed(HID_MAPPING_ATTACK, &value));
        CHECK(value == 0.05f);
        g_axisQueue = {0.9f, 0.05f};
        CHECK(!joy.InternalIsPressed(HID_MAPPING_ATTACK, &value));
        CHECK(value == 0.9f);
        g_axis[17] = -0.5f;
        CHECK(joy.InternalIsPressed(HID_MAPPING_ATTACK, nullptr));

        // IsReleased: digital 0, analog flag decides.
        g_padState[2][5] = 0;
        CHECK(joy.InternalIsReleased(HID_MAPPING_JUMP));
        g_padState[2][5] = 3;
        g_deviceInfo = 1;
        CHECK(!joy.InternalIsReleased(HID_MAPPING_JUMP));
        joy.m_Mappings.dataPtr[1].bAnalogReleasedThisFrame = true;
        CHECK(joy.InternalIsReleased(
            HID_MAPPING_VEHICLE_STEER_X));
        joy.m_Mappings.dataPtr[1].bAnalogReleasedThisFrame =
            false;
        CHECK(!joy.InternalIsReleased(
            HID_MAPPING_VEHICLE_STEER_X));

        // Pressed/Released Positive/Negative from cached value;
        // released tests only the axis magnitude.
        steer.fLastAnalogValue = 0.8f;
        g_axis[16] = -0.2f;
        CHECK(joy.InternalIsPressedPositive(
            HID_MAPPING_VEHICLE_STEER_X));
        CHECK(!joy.InternalIsPressedNegative(
            HID_MAPPING_VEHICLE_STEER_X));
        CHECK(joy.InternalIsReleasedPositive(
            HID_MAPPING_VEHICLE_STEER_X));
        CHECK(!joy.InternalIsReleasedNegative(
            HID_MAPPING_VEHICLE_STEER_X));
        steer.fLastAnalogValue = -0.8f;
        g_axis[16] = 0.9f;
        CHECK(joy.InternalIsPressedNegative(
            HID_MAPPING_VEHICLE_STEER_X));
        CHECK(!joy.InternalIsReleasedNegative(
            HID_MAPPING_VEHICLE_STEER_X));
        g_axis[16] = 0.2f;
        CHECK(joy.InternalIsReleasedNegative(
            HID_MAPPING_VEHICLE_STEER_X));

        // Context-button fallback (ENTER_CAR is button 4).
        g_deviceInfo = 0;
        g_padState[2][4] = 0;
        g_keyboardDown = 1;
        value = 7.0f;
        CHECK(joy.InternalIsPressed(HID_MAPPING_ENTER_CAR,
                                    &value));
        CHECK(value == 0.0f); // digital write, not fallback
        CHECK(joy.m_bContextButtonActive);
        CHECK(g_lastKey == KK_F1);
        // Released fallback needs the pad button held (else the
        // digital test fires first) and the key up.
        g_padState[2][4] = 3;
        g_keyboardDown = 0;
        CHECK(joy.InternalIsReleased(HID_MAPPING_ENTER_CAR));
        CHECK(!joy.m_bContextButtonActive);
        CHECK(!joy.InternalIsReleased(HID_MAPPING_ENTER_CAR));
        // Device info present blocks the fallback.
        g_padState[2][4] = 0;
        g_keyboardDown = 1;
        g_deviceInfo = 1;
        CHECK(!joy.InternalIsPressed(HID_MAPPING_ENTER_CAR,
                                     nullptr));
        CHECK(!joy.m_bContextButtonActive);
        g_deviceInfo = 0;

        // GetHelpSprite: (left,bottom) / (right,top) quirk.
        CVector2D pos, size;
        CHECK(joy.InternalGetHelpSprite("x", HID_MAPPING_ATTACK,
                                        &pos, &size) ==
              &joy.m_Sprite);
        CHECK(pos.x == 0.1f && pos.y == 0.4f);
        CHECK(size.x == 0.3f && size.y == 0.2f);
        CHECK(joy.InternalGetHelpSprite("x", HID_MAPPING_ATTACK,
                                        nullptr, nullptr) ==
              &joy.m_Sprite);
        CHECK(!joy.lastNegated);
    }
    CHECK(g_spriteDtorCalls == 1);
    CHECK(CHIDJoystick::InstanceEverCreated()); // never cleared

    {
        TestJoystick joy("padtex");
        CHECK(g_loadDbCalls == 1 && g_unloadDbCalls == 1);
        CHECK(std::strcmp(g_textureName, "padtex") == 0);
        CHECK(joy.m_Sprite.m_pTexture != nullptr);
        // First-match fallback block: first entry id 5, second
        // id 4, both unpressed -> fallback still false.
        joy.AddMapping(5, HID_MAPPING_ENTER_CAR);
        joy.AddMapping(4, HID_MAPPING_ENTER_CAR);
        g_padState[2][5] = 0;
        g_padState[2][4] = 0;
        g_keyboardDown = 1;
        g_deviceInfo = 0;
        CHECK(!joy.InternalIsPressed(HID_MAPPING_ENTER_CAR,
                                     nullptr));
        CHECK(!joy.m_bContextButtonActive);

        // DrawHelpIcon with texture: full z square, grey,
        // alpha = type, UV corners (l,b)(r,b)(l,t)(r,t).
        joy.InternalDrawHelpIcon("x", HID_MAPPING_ATTACK, 10, 20,
                                 30, 128, true);
        CHECK(g_drawCalls == 1);
        CHECK(joy.lastNegated);
        CHECK(g_drawRect.left == 10.0f);
        CHECK(g_drawRect.top == 50.0f);
        CHECK(g_drawRect.right == 40.0f);
        CHECK(g_drawRect.bottom == 20.0f);
        CHECK(g_drawColour[0] == 192 && g_drawColour[3] == 128);
        CHECK(g_drawUV[0] == 0.1f && g_drawUV[1] == 0.4f);
        CHECK(g_drawUV[2] == 0.3f && g_drawUV[3] == 0.4f);
        CHECK(g_drawUV[4] == 0.1f && g_drawUV[5] == 0.2f);
        CHECK(g_drawUV[6] == 0.3f && g_drawUV[7] == 0.2f);
    }

    if (failures == 0)
        std::printf("test_hid_joystick OK\n");
    return failures ? 1 : 0;
}
