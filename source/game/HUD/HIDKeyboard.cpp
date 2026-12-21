// CHIDKeyboard — see HIDKeyboard.h. Reimplemented from the
// arm64 disassembly of the locked target build; addresses in
// comments are that build's. Status: reversed, NOT yet
// verified on device.

#include "HIDKeyboard.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h> // strcasecmp

// External, not yet reversed (natural mangling = original).
// Key/button state 2 is pressed, 0 is released (TERAMATI from
// the |1 == 3 / == 0 tests in this class).
int32 LIB_KeyboardState(OSKeyboardKey key);    // 0x327104
int32 LIB_PointerGetButton(int32 pointer,
                           int32 button);      // 0x32703C
float LIB_PointerGetWheel(int32 pointer);      // 0x3270C8
double OS_TimeAccurate();                      // 0x31FA84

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
class CFont {
public:
    static void SetBackground(uint8 on, uint8 outline);
    static void SetOrientation(uint8 orientation);
    static void SetCentreSize(float size);
    static void SetProportional(uint8 on);
    static void SetEdge(int8 amount);
    static void SetFontStyle(uint8 style);
    static void SetColor(CRGBA colour);
    static void SetDropColor(CRGBA colour);
    static void SetScale(float scale);
    static float GetStringWidth(GxtChar* str, uint8 wholeString,
                                uint8 proportional);
    static float GetHeight(bool useRenderState);
    static void PrintString(float x, float y, GxtChar* str);
    static void RenderFontBuffer();
};
class CText {
public:
    GxtChar* Get(const char* key);
};
extern CText TheText;
class CCheat {
public:
    static bool m_bShowMappings;
};
struct RsGlobalType {
    int32 pad0;
    int32 pad1;
    int32 maximumWidth;  // +0x8, the field Flush reads
    int32 maximumHeight; // +0xC
};
extern RsGlobalType RsGlobal;
class CFileMgr {
public:
    static void SetDir(const char* dir);
    static void SetDirMyDocuments();
    static unsigned long long OpenFile(const char* name, const char* mode);
    static unsigned long long OpenFileForWriting(const char* name);
    static int32 CloseFile(unsigned long long file);
    static int32 Write(unsigned long long file, char* buf, int32 size);
};
class CFileLoader {
public:
    static char* LoadLine(unsigned long long file);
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

namespace {

// OSArray<T>::Add as inlined throughout this class (TERAMATI):
// grow to (needed * 4) / 3 + 3 when full, whole-struct copy.
template <typename T>
void OSArrayAdd(OSArray<T>& array, const T& entry) {
    uint32 needed = array.numEntries + 1;
    if (array.numAlloced < needed) {
        uint32 newAlloced = (needed * 4) / 3 + 3;
        T* newData = static_cast<T*>(
            std::malloc(newAlloced * sizeof(T)));
        if (array.dataPtr) {
            std::memcpy(newData, array.dataPtr,
                        array.numEntries * sizeof(T));
            std::free(array.dataPtr);
        }
        array.numAlloced = newAlloced;
        array.dataPtr = newData;
    }
    array.dataPtr[array.numEntries++] = entry;
}

// Pressed test shared by InternalIsPressed (TERAMATI): the
// result is 3 when pressed, 1 otherwise.
int32 EntryPressedState(const KeyboardButtonMapping& entry) {
    if (entry.key <= KK_BACKSPACE1)
        return LIB_KeyboardState(entry.key) | 1;
    if (entry.MouseButton < MOUSE_WHEEL_FORWARD)
        return LIB_PointerGetButton(0, entry.MouseButton) | 1;
    if (entry.MouseButton == MOUSE_WHEEL_FORWARD &&
        LIB_PointerGetWheel(0) > 0.0f)
        return 3;
    if (entry.MouseButton == MOUSE_WHEEL_BACKWARD &&
        LIB_PointerGetWheel(0) < 0.0f)
        return 3;
    return 1;
}

// Released test shared by InternalIsReleased and
// InternalIsDoubleTapped (TERAMATI). Wheel mappings count
// wheel movement as released too.
bool EntryReleased(const KeyboardButtonMapping& entry) {
    if (entry.key <= KK_BACKSPACE1)
        return LIB_KeyboardState(entry.key) == 0;
    if (entry.MouseButton < MOUSE_WHEEL_FORWARD)
        return LIB_PointerGetButton(0, entry.MouseButton) == 0;
    if (entry.MouseButton == MOUSE_WHEEL_FORWARD)
        return LIB_PointerGetWheel(0) > 0.0f;
    if (entry.MouseButton == MOUSE_WHEEL_BACKWARD)
        return LIB_PointerGetWheel(0) < 0.0f;
    return false;
}

const char* const kMouseTags[NUM_MOUSE_BUTTON_MAPPINGS] = {
    "KEY_LMB", "KEY_RMB", "KEY_MMB", "KEY_WFD", "KEY_WBD",
};

} // namespace

OSArray<KeyPair> CHIDKeyboard::m_KeyPairs; // 0x8BE730

CHIDKeyboard::CHIDKeyboard(const char* name)
    : m_Mappings{0, 0, nullptr}, m_nNumTextQueued(0) {
    CSprite2d_Ctor(&m_Sprite);
    // The static pair table is reset and refilled on every
    // construction (TERAMATI); KK_AT/KK_BACKSPACE1 are absent.
    static const struct {
        OSKeyboardKey key;
        const char* tag;
    } kPairs[] = {
        {KK_ESCAPE, "KEY_ESC"},     {KK_F1, "KEY_F1"},
        {KK_F2, "KEY_F2"},          {KK_F3, "KEY_F3"},
        {KK_F4, "KEY_F4"},          {KK_F5, "KEY_F5"},
        {KK_F6, "KEY_F6"},          {KK_F7, "KEY_F7"},
        {KK_F8, "KEY_F8"},          {KK_F9, "KEY_F9"},
        {KK_F10, "KEY_F10"},        {KK_F11, "KEY_F11"},
        {KK_F12, "KEY_F12"},        {KK_TILDE, "KEY_TLD"},
        {KK_0, "KEY_0"},            {KK_1, "KEY_1"},
        {KK_2, "KEY_2"},            {KK_3, "KEY_3"},
        {KK_4, "KEY_4"},            {KK_5, "KEY_5"},
        {KK_6, "KEY_6"},            {KK_7, "KEY_7"},
        {KK_8, "KEY_8"},            {KK_9, "KEY_9"},
        {KK_MINUS, "KEY_MNS"},      {KK_EQUALS, "KEY_EQS"},
        {KK_BACKSPACE, "KEY_BSP"},  {KK_TAB, "KEY_TAB"},
        {KK_Q, "KEY_Q"},            {KK_W, "KEY_W"},
        {KK_E, "KEY_E"},            {KK_R, "KEY_R"},
        {KK_T, "KEY_T"},            {KK_Y, "KEY_Y"},
        {KK_U, "KEY_U"},            {KK_I, "KEY_I"},
        {KK_O, "KEY_O"},            {KK_P, "KEY_P"},
        {KK_LEFTBRACKET, "KEY_LBK"},
        {KK_RIGHTBRACKET, "KEY_RBK"},
        {KK_BACKSLASH, "KEY_BSH"},  {KK_CAPSLOCK, "KEY_CPL"},
        {KK_A, "KEY_A"},            {KK_S, "KEY_S"},
        {KK_D, "KEY_D"},            {KK_F, "KEY_F"},
        {KK_G, "KEY_G"},            {KK_H, "KEY_H"},
        {KK_J, "KEY_J"},            {KK_K, "KEY_K"},
        {KK_L, "KEY_L"},            {KK_SEMICOLON, "KEY_SEM"},
        {KK_APOSTROPHE, "KEY_APO"}, {KK_ENTER, "KEY_ETR"},
        {KK_LEFTSHIFT, "KEY_LSH"},  {KK_Z, "KEY_Z"},
        {KK_X, "KEY_X"},            {KK_C, "KEY_C"},
        {KK_V, "KEY_V"},            {KK_B, "KEY_B"},
        {KK_N, "KEY_N"},            {KK_M, "KEY_M"},
        {KK_COMMA, "KEY_CMA"},      {KK_PERIOD, "KEY_PER"},
        {KK_FORWARDSLASH, "KEY_FSL"},
        {KK_RIGHTSHIFT, "KEY_RSH"}, {KK_LEFTCONTROL, "KEY_LCT"},
        {KK_LEFTALT, "KEY_LAL"},    {KK_SPACE, "KEY_SPC"},
        {KK_RIGHTALT, "KEY_RAL"},   {KK_RIGHTCONTROL, "KEY_RCT"},
        {KK_PRINTSCREEN, "KEY_PSC"}, {KK_PAUSE, "KEY_PAU"},
        {KK_INSERT, "KEY_INS"},     {KK_DELETE, "KEY_DEL"},
        {KK_HOME, "KEY_HOM"},       {KK_END, "KEY_END"},
        {KK_PAGEUP, "KEY_PUP"},     {KK_PAGEDOWN, "KEY_PDN"},
        {KK_ARROWUP, "KEY_ARU"},    {KK_ARROWDOWN, "KEY_ARD"},
        {KK_ARROWLEFT, "KEY_ARL"},  {KK_ARROWRIGHT, "KEY_ARR"},
        {KK_NPDIVIDE, "KEY_DIV"},   {KK_NPMULTIPLY, "KEY_MUL"},
        {KK_NPMINUS, "KEY_MIN"},    {KK_NP7, "KEY_NM7"},
        {KK_NP8, "KEY_NM8"},        {KK_NP9, "KEY_NM9"},
        {KK_PLUS, "KEY_PLS"},       {KK_NP4, "KEY_NM4"},
        {KK_NP5, "KEY_NM5"},        {KK_NP6, "KEY_NM6"},
        {KK_NP1, "KEY_NM1"},        {KK_NP2, "KEY_NM2"},
        {KK_NP3, "KEY_NM3"},        {KK_NP0, "KEY_NM0"},
        {KK_NPPERIOD, "KEY_NPR"},
    };
    m_KeyPairs.numEntries = 0;
    for (const auto& pair : kPairs)
        OSArrayAdd(m_KeyPairs, KeyPair(pair.key, pair.tag));
    if (name) {
        TextureDatabaseRuntime* db =
            CTouchInterface::LoadTextureDB();
        CSprite2d_SetTexture(&m_Sprite,
                             const_cast<char*>(name));
        CTouchInterface::UnloadTextureDB(db);
    }
}

CHIDKeyboard::~CHIDKeyboard() {
    CSprite2d_Dtor(&m_Sprite);
    m_Mappings.numEntries = 0;
    if (m_Mappings.dataPtr) {
        std::free(m_Mappings.dataPtr);
        m_Mappings.dataPtr = nullptr;
    }
    m_Mappings.numAlloced = 0;
}

void CHIDKeyboard::DoDefaultMappings() {}

HIDInputType CHIDKeyboard::InternalGetInputType() {
    return HID_INPUT_TYPE_KEYBOARD;
}

bool CHIDKeyboard::InternalImplements(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++)
        if (m_Mappings.dataPtr[i].mapping == mapping)
            return true;
    return false;
}

bool CHIDKeyboard::InternalReplaces(HIDMapping mapping) {
    if (CCheat::m_bShowMappings)
        return false;
    switch (mapping) {
    case HID_MAPPING_MISSION_START_AND_CANCEL:
    case HID_MAPPING_MAGNET:
    case HID_MAPPING_SKIP_CUTSCENE:
    case HID_MAPPING_GANG_RECRUIT:
    case HID_MAPPING_GANG_IGNORE:
    case HID_MAPPING_GANG_FOLLOW:
    case HID_MAPPING_GANG_HOLD_POSITION:
    case HID_MAPPING_RHYTHM_UP:
    case HID_MAPPING_RHYTHM_DOWN:
    case HID_MAPPING_RHYTHM_LEFT:
    case HID_MAPPING_RHYTHM_RIGHT:
    case HID_MAPPING_DROP_CRANE:
    case HID_MAPPING_ACCEPT:
    case HID_MAPPING_CANCEL:
    case HID_MAPPING_GRAB:
    case HID_MAPPING_STINGER:
    case HID_MAPPING_MENU_DOWN:
    case HID_MAPPING_MENU_UP:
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

bool CHIDKeyboard::InternalIsDoubleTapped(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        if (!EntryReleased(entry))
            continue;
        if (OS_TimeAccurate() -
                static_cast<double>(entry.fLastReleaseTime) <
            static_cast<double>(0.33f))
            return true;
    }
    return false;
}

bool CHIDKeyboard::InternalIsJustPressed(HIDMapping mapping) {
    // Quirk (TERAMATI): dispatches slot 5, InternalIsReleased.
    return InternalIsReleased(mapping);
}

bool CHIDKeyboard::InternalIsPressed(HIDMapping mapping,
                                     float* value) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping != mapping)
            continue;
        int32 state = EntryPressedState(entry);
        if (value)
            *value = state == 3
                         ? (entry.bNegate ? -1.0f : 1.0f)
                         : 0.0f;
        if (state == 3)
            return true;
    }
    return false;
}

bool CHIDKeyboard::InternalIsReleased(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping == mapping && EntryReleased(entry))
            return true;
    }
    return false;
}

float CHIDKeyboard::InternalGetMappingWeight(HIDMapping mapping) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping == mapping)
            return entry.MouseButton == MOUSE_WHEEL_FORWARD ||
                           entry.MouseButton ==
                               MOUSE_WHEEL_BACKWARD
                       ? 0.25f
                       : 1.0f;
    }
    return 1.0f;
}

void CHIDKeyboard::InternalCacheAnalogValues(uint32) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.key <= KK_BACKSPACE1) {
            if (LIB_KeyboardState(entry.key) == 0)
                entry.fLastReleaseTime =
                    static_cast<float>(OS_TimeAccurate());
        } else if (entry.MouseButton < MOUSE_WHEEL_FORWARD) {
            if (LIB_PointerGetButton(0, entry.MouseButton) == 0)
                entry.fLastReleaseTime =
                    static_cast<float>(OS_TimeAccurate());
        } else if (entry.MouseButton <= MOUSE_WHEEL_BACKWARD) {
            // Quirk (TERAMATI): wheel result discarded, the
            // release time is never updated for mouse entries.
            LIB_PointerGetWheel(0);
        }
    }
}

void CHIDKeyboard::AddMapping(OSKeyboardKey key, HIDMapping mapping,
                              bool negate, MouseButtons mouse) {
    KeyboardButtonMapping entry;
    entry.key = key;
    entry.mapping = mapping;
    entry.bNegate = negate;
    entry.MouseButton = mouse;
    entry.fLastReleaseTime = 0.0f;
    OSArrayAdd(m_Mappings, entry);
}

void CHIDKeyboard::ReplaceMapping(HIDMapping mapping,
                                  OSKeyboardKey key, bool negate,
                                  MouseButtons mouse) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping == mapping && entry.bNegate == negate) {
            entry.key = key;
            entry.MouseButton = mouse;
        }
    }
}

void CHIDKeyboard::QueueTextRender(HIDMapping mapping, float x,
                                   float y, float height,
                                   int32 alpha, bool negated) {
    if (m_nNumTextQueued > 99)
        return;
    m_QueuedText[m_nNumTextQueued++] =
        QueuedText(mapping, x, y, height, alpha, negated);
}

void CHIDKeyboard::InternalRemoveQueuedText() {
    m_nNumTextQueued = 0;
}

void CHIDKeyboard::InternalDrawHelpIcon(const char* name,
                                        HIDMapping mapping,
                                        float x, float y, float z,
                                        int32 type, bool negated) {
    if (!m_Sprite.m_pTexture)
        return;
    CRect uv = FindUVsFromMapping(name, mapping, negated);
    float height = z * 0.8f;
    float margin = (z - height) * 0.5f;
    CRect rect(x + margin, y + z - margin, x + z - margin,
               y + margin);
    CRGBA colour(192, 192, 192, static_cast<uint8>(type));
    CSprite2d_Draw(&m_Sprite, rect, colour, uv.left, uv.bottom,
                   uv.right, uv.bottom, uv.left, uv.top, uv.right,
                   uv.top);
    if (uv.left == 0.0f && uv.bottom == 0.0f)
        QueueTextRender(mapping, x + margin, y + margin, height,
                        type, negated);
}

CSprite2d* CHIDKeyboard::InternalGetHelpSprite(const char* name,
                                               HIDMapping mapping,
                                               CVector2D* pos,
                                               CVector2D* size) {
    CRect uv = FindUVsFromMapping(name, mapping, false);
    if (pos)
        *pos = CVector2D(uv.left, uv.bottom);
    if (size)
        *size = CVector2D(uv.right, uv.top);
    return &m_Sprite;
}

void CHIDKeyboard::InternalFlushQueuedText() {
    for (int32 i = 0; i < m_nNumTextQueued; i++) {
        const QueuedText& queued = m_QueuedText[i];
        CFont::SetBackground(0, 0);
        CFont::SetOrientation(0);
        CFont::SetCentreSize(
            static_cast<float>(RsGlobal.maximumWidth) / 640.0f *
            640.0f);
        CFont::SetProportional(1);
        CFont::SetEdge(1);
        CFont::SetFontStyle(1);
        CFont::SetColor(CRGBA(255, 255, 255,
                              static_cast<uint8>(queued.m_nAlpha)));
        CFont::SetDropColor(CRGBA(
            0, 0, 0, static_cast<uint8>(queued.m_nAlpha)));
        for (uint32 j = 0; j < m_Mappings.numEntries; j++) {
            const KeyboardButtonMapping& entry =
                m_Mappings.dataPtr[j];
            if (entry.mapping != queued.m_Mapping ||
                entry.bNegate != queued.m_bNegated)
                continue;
            if (entry.key > KK_BACKSPACE1)
                break;
            GxtChar* text = TheText.Get(GetTagName(entry.key));
            float scale = queued.m_fHeight * 0.045f;
            CFont::SetScale(scale);
            float width = CFont::GetStringWidth(text, 1, 0);
            if (width > queued.m_fHeight * 0.9f)
                CFont::SetScale(scale * (queued.m_fHeight * 0.9f /
                                         width));
            float halfHeight = CFont::GetHeight(false) * 0.5f;
            CFont::PrintString(queued.m_fX + halfHeight,
                               queued.m_fY + halfHeight -
                                   queued.m_fX * 0.5f,
                               text);
            CFont::SetEdge(0);
            CFont::RenderFontBuffer();
            break;
        }
    }
    m_nNumTextQueued = 0;
}

const char* CHIDKeyboard::GetTagName(OSKeyboardKey key) {
    for (uint32 i = 0; i < m_KeyPairs.numEntries; i++)
        if (m_KeyPairs.dataPtr[i].m_key == key)
            return m_KeyPairs.dataPtr[i].m_szTag;
    return "KEY_UNK";
}

GxtChar* CHIDKeyboard::GetMappingString(OSKeyboardKey key) {
    return TheText.Get(GetTagName(key));
}

GxtChar* CHIDKeyboard::GetMappingString(HIDMapping mapping,
                                        bool negated) {
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        if (entry.mapping == mapping && entry.bNegate == negated) {
            if (entry.key == KK_MAX &&
                entry.MouseButton < NUM_MOUSE_BUTTON_MAPPINGS)
                return TheText.Get(kMouseTags[entry.MouseButton]);
            return TheText.Get(GetTagName(entry.key));
        }
    }
    return TheText.Get(GetTagName(KK_MAX));
}

void CHIDKeyboard::SaveMappingsToDisk() {
    CFileMgr::SetDirMyDocuments();
    unsigned long long file =
        CFileMgr::OpenFileForWriting("KeyboardMappings.cfg");
    char buf[512];
    std::strcpy(buf,
                "; Key, Mapping, Negate (used internally)\n");
    CFileMgr::Write(file, buf,
                    static_cast<int32>(std::strlen(buf)));
    std::strcpy(buf, ";-----------------------------------\n");
    CFileMgr::Write(file, buf,
                    static_cast<int32>(std::strlen(buf)));
    for (uint32 i = 0; i < m_Mappings.numEntries; i++) {
        const KeyboardButtonMapping& entry = m_Mappings.dataPtr[i];
        char keyTag[256]; // uninitialised when key == KK_MAX and
                          // MouseButton > 4 (quirk, TERAMATI)
        if (entry.key == KK_MAX) {
            if (entry.MouseButton <= MOUSE_WHEEL_BACKWARD)
                std::strcpy(keyTag, kMouseTags[entry.MouseButton]);
        } else {
            std::strcpy(keyTag, GetTagName(entry.key));
        }
        std::sprintf(
            buf, "%s %s %s\n", keyTag,
            CHID::m_MappingPairs
                .dataPtr[entry.mapping]
                .m_szMapping,
            entry.bNegate ? "YES" : "NO");
        CFileMgr::Write(file, buf,
                        static_cast<int32>(std::strlen(buf)));
    }
    CFileMgr::CloseFile(file);
    CFileMgr::SetDir("");
}

bool CHIDKeyboard::LoadMappingsFromDisk(bool myDocuments) {
    if (myDocuments)
        CFileMgr::SetDirMyDocuments();
    else
        CFileMgr::SetDir("data");
    unsigned long long file =
        CFileMgr::OpenFile("KeyboardMappings.cfg", "rb");
    if (!file) {
        CFileMgr::SetDir("");
        return false;
    }
    m_Mappings.numEntries = 0;
    char* line;
    while ((line = CFileLoader::LoadLine(file)) != nullptr) {
        if (line[0] == '\0' || std::strchr(line, ';'))
            continue;
        char keyTag[256];
        char mappingName[256];
        char negate[256];
        std::sscanf(line, "%s %s %s", keyTag, mappingName,
                    negate);
        OSKeyboardKey key = KK_MAX;
        for (uint32 i = 0; i < m_KeyPairs.numEntries; i++) {
            if (strcasecmp(keyTag,
                           m_KeyPairs.dataPtr[i].m_szTag) == 0) {
                key = m_KeyPairs.dataPtr[i].m_key;
                break;
            }
        }
        MouseButtons mouse;
        if (strcasecmp(keyTag, "KEY_LMB") == 0)
            mouse = LEFT_MOUSE_BUTTON;
        else if (strcasecmp(keyTag, "KEY_RMB") == 0)
            mouse = RIGHT_MOUSE_BUTTON;
        else if (strcasecmp(keyTag, "KEY_MMB") == 0)
            mouse = MIDDLE_MOUSE_BUTTON;
        else if (strcasecmp(keyTag, "KEY_WFD") == 0)
            mouse = MOUSE_WHEEL_FORWARD;
        else if (strcasecmp(keyTag, "KEY_WBD") == 0)
            // Quirk (TERAMATI): KEY_WBD yields -1, anything
            // unrecognised yields MOUSE_WHEEL_BACKWARD.
            mouse = static_cast<MouseButtons>(-1);
        else
            mouse = MOUSE_WHEEL_BACKWARD;
        HIDMapping mapping = CHID::GetMappingByName(mappingName);
        if (mapping == HID_MAPPING_UNKNOWN)
            continue;
        AddMapping(key, mapping, strcasecmp(negate, "YES") == 0,
                   mouse);
    }
    CFileMgr::SetDir("");
    CFileMgr::CloseFile(file);
    return true;
}

void CHIDKeyboard::RestoreDefaultMappings() {
    // Quirk (TERAMATI): instance 0, not the current instance.
    if (CHID::m_pInstance[0] &&
        CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
        static_cast<CHIDKeyboard*>(CHID::m_pInstance[0])
            ->DoDefaultMappings();
}
