#pragma once

#include "HID.h" // CHID, HIDMapping, HIDInputType, OSArray, CSprite2d

// CHIDKeyboard — FrontEnd/HIDKeyboard.cpp in the original
// (DWARF HIDKeyboard.h:87, byte_size 0x988, vtable 0x825870,
// 23 slots: CHID's 21 plus FindUVsFromMapping 21 and
// DoDefaultMappings 22). All 26 ledger CHIDKeyboard symbols
// reimplemented in HIDKeyboard.cpp from the arm64 disassembly
// at 0x34C2C0..0x35161C of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Abstract: FindUVsFromMapping is pure virtual (slot 21);
// CHIDKeyboardPC implements it. The deleting destructor (D0,
// 0x351618) is a bare `brk #1` trap in the original; the
// compiler-generated D0 here deletes normally (quirk noted,
// not kept, same as CHID).
//
// Layout, enum values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members/methods are protected in the original; public here
// so tests and VALIDATE_OFFSET can name them (layout and
// mangling unaffected, same as HID.h).
//
// NOTE (integration/dedupe, coordinator): HID.h is the
// canonical CHID/HIDMapping header. OSKeyboardKey (typedef of
// an anonymous enum, OSKeyboard.h:13) and MouseButtons
// (HIDKeyboard.h:52) are defined here in full;
// KeyboardControlsScreen.h carries a one-enumerator
// OSKeyboardKey + full MouseButtons copy, and CRect/GxtChar
// below duplicate Renderer/Sprite2d.h / HUD/Font.h minimals —
// including those next to this header is a redefinition until
// deduped. KeyboardControlsScreen.cpp reaches this class
// through asm labels and will duplicate at integration.
//
// Quirks kept (TERAMATI):
// - InternalIsJustPressed tail-dispatches vtable slot 5
//   (InternalIsReleased), not slot 3.
// - InternalReplaces returns false while
//   CCheat::m_bShowMappings is set, and for a fixed set of
//   mappings; otherwise it is InternalImplements.
// - Key state 2 means pressed (state | 1 == 3); state 0
//   means released. Wheel mappings count as both pressed and
//   released when the wheel moves their way, and
//   InternalCacheAnalogValues never updates a mouse mapping's
//   fLastReleaseTime (wheel calls' results are discarded).
// - The ctor resets the static m_KeyPairs and refills it with
//   98 pairs (KK_ESCAPE..KK_NPPERIOD; KK_AT/KK_BACKSPACE1 are
//   absent, so their tag is "KEY_UNK"). It does not call
//   DoDefaultMappings or LoadMappingsFromDisk.
// - LoadMappingsFromDisk: "KEY_WBD" yields MouseButton -1 and
//   an unrecognised key tag yields 4 (MOUSE_WHEEL_BACKWARD);
//   sscanf's result is unchecked; a line containing ';'
//   anywhere is skipped.
// - RestoreDefaultMappings acts on CHID::m_pInstance[0], not
//   the current instance, and only when the input type is
//   keyboard.
// - InternalFlushQueuedText prints at
//   (m_fX + fontHeight/2, m_fY + fontHeight/2 - m_fX/2) and
//   sets the centre size to width/640*640.
// - InternalGetHelpSprite stores (uv.left, uv.bottom) in *pos
//   and (uv.right, uv.top) in *size.
// - InternalDrawHelpIcon queues text only when the UV rect's
//   left and bottom are both 0.

using GxtChar = uint16; // DWARF typedef (Char16)

// CRect (Maths/Rect.h:12, size 0x10; minimal copy, see note).
class CRect {
public:
    float left;   // 0x00
    float top;    // 0x04
    float right;  // 0x08
    float bottom; // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// OSKeyboardKey (OSKeyboard.h:13, DWARF enumerators).
enum OSKeyboardKey : int32 {
    KK_ESCAPE = 0,
    KK_F1 = 1,
    KK_F2 = 2,
    KK_F3 = 3,
    KK_F4 = 4,
    KK_F5 = 5,
    KK_F6 = 6,
    KK_F7 = 7,
    KK_F8 = 8,
    KK_F9 = 9,
    KK_F10 = 10,
    KK_F11 = 11,
    KK_F12 = 12,
    KK_TILDE = 13,
    KK_0 = 14,
    KK_1 = 15,
    KK_2 = 16,
    KK_3 = 17,
    KK_4 = 18,
    KK_5 = 19,
    KK_6 = 20,
    KK_7 = 21,
    KK_8 = 22,
    KK_9 = 23,
    KK_MINUS = 24,
    KK_EQUALS = 25,
    KK_BACKSPACE = 26,
    KK_TAB = 27,
    KK_Q = 28,
    KK_W = 29,
    KK_E = 30,
    KK_R = 31,
    KK_T = 32,
    KK_Y = 33,
    KK_U = 34,
    KK_I = 35,
    KK_O = 36,
    KK_P = 37,
    KK_LEFTBRACKET = 38,
    KK_RIGHTBRACKET = 39,
    KK_BACKSLASH = 40,
    KK_CAPSLOCK = 41,
    KK_A = 42,
    KK_S = 43,
    KK_D = 44,
    KK_F = 45,
    KK_G = 46,
    KK_H = 47,
    KK_J = 48,
    KK_K = 49,
    KK_L = 50,
    KK_SEMICOLON = 51,
    KK_APOSTROPHE = 52,
    KK_ENTER = 53,
    KK_LEFTSHIFT = 54,
    KK_Z = 55,
    KK_X = 56,
    KK_C = 57,
    KK_V = 58,
    KK_B = 59,
    KK_N = 60,
    KK_M = 61,
    KK_COMMA = 62,
    KK_PERIOD = 63,
    KK_FORWARDSLASH = 64,
    KK_RIGHTSHIFT = 65,
    KK_LEFTCONTROL = 66,
    KK_LEFTALT = 67,
    KK_SPACE = 68,
    KK_RIGHTALT = 69,
    KK_RIGHTCONTROL = 70,
    KK_PRINTSCREEN = 71,
    KK_PAUSE = 72,
    KK_INSERT = 73,
    KK_DELETE = 74,
    KK_HOME = 75,
    KK_END = 76,
    KK_PAGEUP = 77,
    KK_PAGEDOWN = 78,
    KK_ARROWUP = 79,
    KK_ARROWDOWN = 80,
    KK_ARROWLEFT = 81,
    KK_ARROWRIGHT = 82,
    KK_NPDIVIDE = 83,
    KK_NPMULTIPLY = 84,
    KK_NPMINUS = 85,
    KK_NP7 = 86,
    KK_NP8 = 87,
    KK_NP9 = 88,
    KK_PLUS = 89,
    KK_NP4 = 90,
    KK_NP5 = 91,
    KK_NP6 = 92,
    KK_NP1 = 93,
    KK_NP2 = 94,
    KK_NP3 = 95,
    KK_NP0 = 96,
    KK_NPPERIOD = 97,
    KK_AT = 98,
    KK_BACKSPACE1 = 99,
    KK_MAX = 100,
};

// MouseButtons (HIDKeyboard.h:52, DWARF enumerators).
enum MouseButtons : int32 {
    LEFT_MOUSE_BUTTON = 0,
    RIGHT_MOUSE_BUTTON = 1,
    MIDDLE_MOUSE_BUTTON = 2,
    MOUSE_WHEEL_FORWARD = 3,
    MOUSE_WHEEL_BACKWARD = 4,
    NUM_MOUSE_BUTTON_MAPPINGS = 5,
};

// QueuedText (HIDKeyboard.h:20, size 0x18). Ctors have no
// symbols (inlined in the original, TERAMATI): the default
// ctor sets m_Mapping to -1 and everything else to 0.
struct QueuedText {
    HIDMapping m_Mapping; // 0x00
    float m_fX;           // 0x04
    float m_fY;           // 0x08
    float m_fHeight;      // 0x0C
    int32 m_nAlpha;       // 0x10
    bool m_bNegated;      // 0x14
    // 0x15..0x17 padding

    QueuedText()
        : m_Mapping(static_cast<HIDMapping>(-1)), m_fX(0.0f),
          m_fY(0.0f), m_fHeight(0.0f), m_nAlpha(0),
          m_bNegated(false) {}
    QueuedText(HIDMapping mapping, float x, float y, float height,
               int32 alpha, bool negated)
        : m_Mapping(mapping), m_fX(x), m_fY(y), m_fHeight(height),
          m_nAlpha(alpha), m_bNegated(negated) {}
};
VALIDATE_SIZE(QueuedText, 0x18);
VALIDATE_OFFSET(QueuedText, m_Mapping, 0x0);
VALIDATE_OFFSET(QueuedText, m_fX, 0x4);
VALIDATE_OFFSET(QueuedText, m_fY, 0x8);
VALIDATE_OFFSET(QueuedText, m_fHeight, 0xC);
VALIDATE_OFFSET(QueuedText, m_nAlpha, 0x10);
VALIDATE_OFFSET(QueuedText, m_bNegated, 0x14);

// KeyboardButtonMapping (HIDKeyboard.h:62, size 0x14).
struct KeyboardButtonMapping {
    OSKeyboardKey key;       // 0x00
    HIDMapping mapping;      // 0x04
    bool bNegate;            // 0x08
    // 0x09..0x0B padding (uninitialised stack bytes in the
    // original's AddMapping, TERAMATI; not reproduced)
    MouseButtons MouseButton; // 0x0C
    float fLastReleaseTime;   // 0x10
};
VALIDATE_SIZE(KeyboardButtonMapping, 0x14);
VALIDATE_OFFSET(KeyboardButtonMapping, key, 0x0);
VALIDATE_OFFSET(KeyboardButtonMapping, mapping, 0x4);
VALIDATE_OFFSET(KeyboardButtonMapping, bNegate, 0x8);
VALIDATE_OFFSET(KeyboardButtonMapping, MouseButton, 0xC);
VALIDATE_OFFSET(KeyboardButtonMapping, fLastReleaseTime, 0x10);

// KeyPair (HIDKeyboard.h:73, size 0xC). Ctor has no symbol
// (inlined, TERAMATI); it copies the tag into m_szTag
// (INFERENSI strcpy — every tag the ctor passes fits).
struct KeyPair {
    OSKeyboardKey m_key; // 0x00
    char m_szTag[8];     // 0x04

    KeyPair() = default;
    KeyPair(OSKeyboardKey key, const char* tag) : m_key(key) {
        std::strcpy(m_szTag, tag);
    }
};
VALIDATE_SIZE(KeyPair, 0xC);
VALIDATE_OFFSET(KeyPair, m_key, 0x0);
VALIDATE_OFFSET(KeyPair, m_szTag, 0x4);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class CHIDKeyboard : public CHID {
public:
    OSArray<KeyboardButtonMapping> m_Mappings; // 0x08
    CSprite2d m_Sprite;                        // 0x18
    int32 m_nNumTextQueued;                    // 0x20
    QueuedText m_QueuedText[100];              // 0x24

    // Static (0x8BE730). Refilled by every ctor.
    static OSArray<KeyPair> m_KeyPairs;

    explicit CHIDKeyboard(const char* name); // 0x34C2C0 (C2 only)
    ~CHIDKeyboard() override; // D2 0x3515CC, D0 0x351618 (trap)

    // CHID overrides, slot order.
    bool InternalImplements(HIDMapping mapping) override; // 0
    bool InternalReplaces(HIDMapping mapping) override;   // 1
    bool InternalIsDoubleTapped(HIDMapping mapping) override; // 2
    bool InternalIsJustPressed(HIDMapping mapping) override;  // 3
    bool InternalIsPressed(HIDMapping mapping,
                           float* value) override;    // 4
    bool InternalIsReleased(HIDMapping mapping) override; // 5
    HIDInputType InternalGetInputType() override;     // 6
    void InternalCacheAnalogValues(uint32 instance) override; // 7
    void InternalDrawHelpIcon(const char* name, HIDMapping mapping,
                              float x, float y, float z, int32 type,
                              bool negated) override; // 8
    CSprite2d* InternalGetHelpSprite(const char* name,
                                     HIDMapping mapping,
                                     CVector2D* pos,
                                     CVector2D* size) override; // 9
    float InternalGetMappingWeight(HIDMapping mapping) override; // 15
    void InternalFlushQueuedText() override;  // 16
    void InternalRemoveQueuedText() override; // 17

    // New virtuals.
    virtual CRect FindUVsFromMapping(const char* name,
                                     HIDMapping mapping,
                                     bool negated) = 0; // 21
    virtual void DoDefaultMappings(); // 22, empty (0x35161C)

    void AddMapping(OSKeyboardKey key, HIDMapping mapping,
                    bool negate, MouseButtons mouse); // 0x350C38
    // Rewrites key/mouse of every entry with this mapping and
    // negate flag (TERAMATI).
    void ReplaceMapping(HIDMapping mapping, OSKeyboardKey key,
                        bool negate, MouseButtons mouse); // 0x350D24
    void QueueTextRender(HIDMapping mapping, float x, float y,
                         float height, int32 alpha,
                         bool negated); // 0x3504AC
    GxtChar* GetMappingString(HIDMapping mapping,
                              bool negated); // 0x350EA4
    void SaveMappingsToDisk();               // 0x350FE4
    bool LoadMappingsFromDisk(bool myDocuments); // 0x351250

    static GxtChar* GetMappingString(OSKeyboardKey key); // 0x350750
    static const char* GetTagName(OSKeyboardKey key);    // 0x350E48
    static void RestoreDefaultMappings();                // 0x351544
};

VALIDATE_SIZE(CHIDKeyboard, 0x988);
VALIDATE_OFFSET(CHIDKeyboard, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDKeyboard, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDKeyboard, m_nNumTextQueued, 0x20);
VALIDATE_OFFSET(CHIDKeyboard, m_QueuedText, 0x24);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
