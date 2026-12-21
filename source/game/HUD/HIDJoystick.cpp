// CHIDJoystick — see HIDJoystick.h. Reimplemented from the
// arm64 disassembly of the locked target build; addresses in
// comments are that build's. Status: reversed, NOT yet
// verified on device.

#include "HIDJoystick.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// External, not yet reversed (natural mangling = original).
// Digital state 2 is just-pressed, (state | 1) == 3 pressed,
// 0 released (TERAMATI from the tests in this class).
int32 LIB_GamepadState(int32 gamepad, int32 button); // 0x3271CC
float OS_GamepadAxis(uint32 gamepad, uint32 axis);   // 0x31D754
double OS_TimeAccurate();                            // 0x31FA84
int32 OS_GetDeviceInfo(int32 index);                 // 0x321584
int32 LIB_KeyboardIsDown(OSKeyboardKey key);         // 0x3270E8

// Minimal external class declarations (mangling claimed only;
// dedupe onto the canonical headers at integration).
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // 0x6C5998
    ~CRGBA() {} // inlined empty in the original (no symbol;
    // external decl made rev call the gen_stubs BSS stub
    // _ZN5CRGBAD1Ev = execute BSS, batch51 hud.md)
};
class CCheat {
public:
    static bool m_bShowMappings;
};
struct TextureDatabaseRuntime;
class CTouchInterface {
public:
    static TextureDatabaseRuntime* LoadTextureDB();
    static void UnloadTextureDB(TextureDatabaseRuntime* db);
};

// CSprite2d members (HID.h's minimal has none declared).
void CSprite2d_Ctor(CSprite2d* self)
    asm("_ZN9CSprite2dC1Ev"); // 0x6ECC84
void CSprite2d_Dtor(CSprite2d* self)
    asm("_ZN9CSprite2dD1Ev"); // 0x6ECC8C
void CSprite2d_SetTexture(CSprite2d* self, char* name)
    asm("_ZN9CSprite2d10SetTextureEPc");
void CSprite2d_Draw(CSprite2d* self, const CRect& rect,
                    const CRGBA& colour, float u1, float v1,
                    float u2, float v2, float u3, float v3,
                    float u4, float v4)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");

bool CHIDJoystick::m_bInstanceEverCreated; // 0x8BE72C

CHIDJoystick::CHIDJoystick(const char* name)
    : m_Mappings{0, 0, nullptr} {
    CSprite2d_Ctor(&m_Sprite);
    m_bInstanceEverCreated = true;
    if (name) {
        TextureDatabaseRuntime* db =
            CTouchInterface::LoadTextureDB();
        CSprite2d_SetTexture(&m_Sprite,
                             const_cast<char*>(name));
        CTouchInterface::UnloadTextureDB(db);
    }
    m_bContextButtonActive = false;
}

CHIDJoystick::~CHIDJoystick() {
    CSprite2d_Dtor(&m_Sprite);
    m_Mappings.numEntries = 0;
    if (m_Mappings.dataPtr) {
        std::free(m_Mappings.dataPtr);
        m_Mappings.dataPtr = nullptr;
    }
    m_Mappings.numAlloced = 0;
}

HIDInputType CHIDJoystick::InternalGetInputType() {
    return HID_INPUT_TYPE_JOYPAD;
}

void CHIDJoystick::InternalUpdate() {}

bool CHIDJoystick::InternalImplements(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].mapping == mapping)
            return true;
    return false;
}

bool CHIDJoystick::InternalReplaces(HIDMapping mapping) {
    if (CCheat::m_bShowMappings)
        return false;
    switch (mapping) {
    case HID_MAPPING_RADIO_PREV_STATION:
    case HID_MAPPING_RADIO_NEXT_STATION:
    case HID_MAPPING_VITAL_STATS:
    case HID_MAPPING_NEXT_WEAPON:
    case HID_MAPPING_RADAR:
    case HID_MAPPING_MISSION_START_AND_CANCEL:
    case HID_MAPPING_WEAPON_ZOOM_IN:
    case HID_MAPPING_WEAPON_ZOOM_OUT:
    case HID_MAPPING_MAGNET:
    case HID_MAPPING_SKIP_CUTSCENE:
    case HID_MAPPING_GANG_RECRUIT:
    case HID_MAPPING_GANG_IGNORE:
    case HID_MAPPING_GANG_FOLLOW:
    case HID_MAPPING_GANG_HOLD_POSITION:
    case HID_MAPPING_DROP_CRANE:
    case HID_MAPPING_ACCEPT:
    case HID_MAPPING_CANCEL:
    case HID_MAPPING_GRAB:
    case HID_MAPPING_STINGER:
    case HID_MAPPING_MENU_LEFT:
    case HID_MAPPING_MENU_RIGHT:
    case HID_MAPPING_MENU_ACCEPT:
    case HID_MAPPING_MENU_BACK:
    case HID_MAPPING_GYM_ACTION:
    case HID_MAPPING_GYM_EASIER_LEVEL:
    case HID_MAPPING_GYM_HARDER_LEVEL:
    case HID_MAPPING_BLACK_JACK_SPLIT:
    case HID_MAPPING_BLACK_JACK_DOUBLE:
    case HID_MAPPING_BLACK_JACK_HIT:
    case HID_MAPPING_BLACK_JACK_STAND:
    case HID_MAPPING_PLACE_BET:
    case HID_MAPPING_REMOVE_BET:
    case HID_MAPPING_HELICOPTER_MAGNET_UP:
    case HID_MAPPING_HELICOPTER_MAGNET_DOWN:
        return false;
    default:
        return InternalImplements(mapping);
    }
}

void CHIDJoystick::InternalCacheAnalogValues(uint32 instance) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        JoystickButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.nButtonID <= 15) {
            if (LIB_GamepadState(static_cast<int32>(instance),
                                 entry.nButtonID) == 0)
                entry.fLastReleaseTime =
                    static_cast<float>(OS_TimeAccurate());
            continue;
        }
        entry.bAnalogPressedThisFrame = false;
        entry.bAnalogReleasedThisFrame = false;
        // Each axis test re-reads the axis (TERAMATI); do not
        // cache it into one call.
        if (entry.fLastAnalogValue > 0.5f &&
            OS_GamepadAxis(instance,
                           static_cast<uint32>(entry.nButtonID)) <
                0.5f) {
            entry.fLastReleaseTime =
                static_cast<float>(OS_TimeAccurate());
            entry.bAnalogReleasedThisFrame = true;
        }
        if (entry.fLastAnalogValue < 0.5f &&
            OS_GamepadAxis(instance,
                           static_cast<uint32>(entry.nButtonID)) >
                0.5f)
            entry.bAnalogPressedThisFrame = true;
        entry.fLastAnalogValue = OS_GamepadAxis(
            instance, static_cast<uint32>(entry.nButtonID));
    }
}

bool CHIDJoystick::InternalIsDoubleTapped(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        bool released;
        if (entry.nButtonID <= 15)
            released = LIB_GamepadState(
                           CHID::currentInstanceIndex,
                           entry.nButtonID) == 0;
        else
            released = entry.fLastAnalogValue > 0.5f &&
                       OS_GamepadAxis(
                           static_cast<uint32>(
                               CHID::currentInstanceIndex),
                           static_cast<uint32>(entry.nButtonID)) <
                           0.5f;
        if (released &&
            OS_TimeAccurate() -
                    static_cast<double>(entry.fLastReleaseTime) <
                0.33)
            return true;
    }
    return false;
}

bool CHIDJoystick::InternalIsJustPressed(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        if (entry.nButtonID > 15)
            return entry.bAnalogPressedThisFrame;
        if (LIB_GamepadState(CHID::currentInstanceIndex,
                             entry.nButtonID) == 2)
            return true;
    }
    return false;
}

bool CHIDJoystick::InternalIsPressed(HIDMapping mapping,
                                     float* value) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        if (entry.nButtonID > 15) {
            if (value)
                *value = OS_GamepadAxis(
                    static_cast<uint32>(
                        CHID::currentInstanceIndex),
                    static_cast<uint32>(entry.nButtonID));
            return std::fabs(OS_GamepadAxis(
                       static_cast<uint32>(
                           CHID::currentInstanceIndex),
                       static_cast<uint32>(entry.nButtonID))) >
                   0.1f;
        }
        bool pressed =
            (LIB_GamepadState(CHID::currentInstanceIndex,
                              entry.nButtonID) |
             1) == 3;
        if (value)
            *value = pressed ? 1.0f : 0.0f;
        if (pressed)
            return true;
    }
    // Context-button fallback (TERAMATI): only the first
    // matching entry is consulted.
    if (OS_GetDeviceInfo(1) != 0)
        return false;
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        if (entry.nButtonID != 4)
            return false;
        if (LIB_KeyboardIsDown(KK_F1) == 0)
            return false;
        m_bContextButtonActive = true;
        return true;
    }
    return false;
}

bool CHIDJoystick::InternalIsReleased(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        if (entry.nButtonID > 15)
            return entry.bAnalogReleasedThisFrame;
        if (LIB_GamepadState(CHID::currentInstanceIndex,
                             entry.nButtonID) == 0)
            return true;
    }
    if (OS_GetDeviceInfo(1) != 0)
        return false;
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        if (entry.nButtonID != 4)
            return false;
        if (LIB_KeyboardIsDown(KK_F1) != 0)
            return false;
        if (!m_bContextButtonActive)
            return false;
        m_bContextButtonActive = false;
        return true;
    }
    return false;
}

bool CHIDJoystick::InternalIsReleasedPositive(
    HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping || entry.nButtonID < 16)
            continue;
        if (entry.fLastAnalogValue > 0.5f)
            return std::fabs(OS_GamepadAxis(
                       static_cast<uint32>(
                           CHID::currentInstanceIndex),
                       static_cast<uint32>(entry.nButtonID))) <
                   0.5f;
        return false;
    }
    return false;
}

bool CHIDJoystick::InternalIsReleasedNegative(
    HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping != mapping || entry.nButtonID < 16)
            continue;
        if (entry.fLastAnalogValue < -0.5f)
            return std::fabs(OS_GamepadAxis(
                       static_cast<uint32>(
                           CHID::currentInstanceIndex),
                       static_cast<uint32>(entry.nButtonID))) <
                   0.5f;
        return false;
    }
    return false;
}

bool CHIDJoystick::InternalIsPressedPositive(
    HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping == mapping && entry.nButtonID > 15)
            return entry.fLastAnalogValue > 0.5f;
    }
    return false;
}

bool CHIDJoystick::InternalIsPressedNegative(
    HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping == mapping && entry.nButtonID > 15)
            return entry.fLastAnalogValue < -0.5f;
    }
    return false;
}

bool CHIDJoystick::InternalMappingIsAnalog(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const JoystickButtonMapping& entry =
            m_Mappings.dataPtr[i];
        if (entry.mapping == mapping && entry.nButtonID > 15)
            return true;
    }
    return false;
}

void CHIDJoystick::InternalDrawHelpIcon(const char* name,
                                        HIDMapping mapping,
                                        float x, float y, float z,
                                        int32 type, bool negated) {
    if (!m_Sprite.m_pTexture)
        return;
    CRect uv = FindUVsFromMapping(name, mapping, negated);
    CRect rect(x, y + z, x + z, y);
    CRGBA colour(192, 192, 192, static_cast<uint8>(type));
    CSprite2d_Draw(&m_Sprite, rect, colour, uv.left, uv.bottom,
                   uv.right, uv.bottom, uv.left, uv.top, uv.right,
                   uv.top);
}

CSprite2d* CHIDJoystick::InternalGetHelpSprite(
    const char* name, HIDMapping mapping, CVector2D* pos,
    CVector2D* size) {
    CRect uv = FindUVsFromMapping(name, mapping, false);
    if (pos)
        *pos = CVector2D(uv.left, uv.bottom);
    if (size)
        *size = CVector2D(uv.right, uv.top);
    return &m_Sprite;
}

void CHIDJoystick::AddMapping(int32 buttonID,
                              HIDMapping mapping) {
    // OSArray<T>::Add as inlined here (TERAMATI): grow to
    // (needed * 4) / 3 + 3 when full, whole-struct copy.
    // Padding +0x0A..0x0B is zero in the original (batch37:
    // entries diff @370 rev=0f); aggregate init leaves it
    // indeterminate, so clear the whole entry first.
    JoystickButtonMapping entry;
    std::memset(&entry, 0, sizeof entry);
    entry.nButtonID = buttonID;
    entry.mapping = mapping;
    uint32 needed = m_Mappings.numEntries + 1;
    if (m_Mappings.numAlloced < needed) {
        uint32 newAlloced = (needed * 4) / 3 + 3;
        JoystickButtonMapping* newData =
            static_cast<JoystickButtonMapping*>(std::malloc(
                newAlloced * sizeof(JoystickButtonMapping)));
        if (m_Mappings.dataPtr) {
            std::memcpy(newData, m_Mappings.dataPtr,
                        m_Mappings.numEntries *
                            sizeof(JoystickButtonMapping));
            std::free(m_Mappings.dataPtr);
        }
        m_Mappings.numAlloced = newAlloced;
        m_Mappings.dataPtr = newData;
    }
    m_Mappings.dataPtr[m_Mappings.numEntries++] = entry;
}

int32 CHIDJoystick::GetButtonID(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].mapping == mapping)
            return m_Mappings.dataPtr[i].nButtonID;
    return -1;
}

bool CHIDJoystick::MappingHasButtonID(int32 buttonID) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].nButtonID == buttonID)
            return true;
    return false;
}
