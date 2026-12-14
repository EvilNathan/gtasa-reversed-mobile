#pragma once

#include "HIDKeyboard.h" // CHID, HIDMapping, OSArray, CSprite2d,
                         // CRect, OSKeyboardKey

// CHIDJoystick — FrontEnd/HIDJoystick.cpp in the original
// (DWARF HIDJoystick.h:32, byte_size 0x28, vtable 0x8250E8,
// 22 slots: CHID's 21 plus FindUVsFromMapping 21). All 22
// ledger CHIDJoystick symbols reimplemented in HIDJoystick.cpp
// from the arm64 disassembly at 0x34737C..0x347F08 of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Abstract: FindUVsFromMapping is
// pure virtual (slot 21); the per-pad subclasses implement it.
// The deleting destructor (D0, 0x347F04) is a bare `brk #1`
// trap in the original; the compiler-generated D0 here deletes
// normally (quirk noted, not kept, same as CHID/CHIDKeyboard).
// Only the C2 ctor has a ledger symbol; the compiler also
// emits C1/D1 aliases here (same as CHIDKeyboard).
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. Members
// are protected in the original; public here so tests and
// VALIDATE_OFFSET can name them (layout/mangling unaffected).
// CRect/OSKeyboardKey come from HIDKeyboard.h (see its dedupe
// note); do not include Renderer/Sprite2d.h next to this.
//
// Button ids 0..15 are digital, >= 16 analog (TERAMATI from
// the cmp #0xf / #0x10 tests throughout).
//
// Quirks kept (TERAMATI):
// - InternalReplaces returns false while
//   CCheat::m_bShowMappings is set, and for a fixed set of
//   mappings; otherwise it is InternalImplements (slot 0).
// - InternalCacheAnalogValues: a released digital button's
//   fLastReleaseTime is rewritten every call; an analog entry
//   queries OS_GamepadAxis up to three times per call (the
//   crossing tests and the final fLastAnalogValue store each
//   re-read it), and fLastAnalogValue == 0.5 crosses neither
//   way.
// - InternalIsJustPressed/InternalIsReleased: the first analog
//   entry matching the mapping decides immediately (its
//   bAnalogPressed/ReleasedThisFrame), even when false; later
//   entries are not consulted. Digital just-pressed is state
//   == 2 exactly; digital pressed is (state | 1) == 3.
// - InternalIsPressed: analog decides on the first analog
//   match, re-reading the axis after writing *value, pressed
//   iff fabs(axis) > 0.1f. If nothing pressed and
//   OS_GetDeviceInfo(1) == 0, a context-button fallback checks
//   only the FIRST matching entry: nButtonID == 4 and
//   LIB_KeyboardIsDown(KK_F1) sets m_bContextButtonActive and
//   returns true. InternalIsReleased mirrors it: first match
//   id 4, key up, and m_bContextButtonActive set clears it and
//   returns true. *value is not written by the fallback.
// - InternalIsDoubleTapped never updates fLastReleaseTime; it
//   is true when the button/axis is currently released and
//   OS_TimeAccurate() - fLastReleaseTime < 0.33 (double).
// - InternalIsReleasedPositive/Negative: first analog match
//   decides; the current axis is only magnitude-tested
//   (fabs(axis) < 0.5f), its sign is not checked.
// - InternalDrawHelpIcon draws the full z-by-z square
//   CRect(x, y + z, x + z, y) with colour (192,192,192,type)
//   and no queued text; it does nothing without a texture.
// - InternalGetHelpSprite stores (uv.left, uv.bottom) in *pos
//   and (uv.right, uv.top) in *size.
// - GetButtonID returns -1 when the mapping is absent.
// - The ctor sets the static m_bInstanceEverCreated; nothing
//   ever clears it (dtor included).

// JoystickButtonMapping (HIDJoystick.h:19, size 0x14).
struct JoystickButtonMapping {
    int32 nButtonID;               // 0x00
    HIDMapping mapping;            // 0x04
    bool bAnalogPressedThisFrame;  // 0x08
    bool bAnalogReleasedThisFrame; // 0x09
    // 0x0A..0x0B padding (zeroed by AddMapping, TERAMATI)
    float fLastAnalogValue;        // 0x0C
    float fLastReleaseTime;        // 0x10
};
VALIDATE_SIZE(JoystickButtonMapping, 0x14);
VALIDATE_OFFSET(JoystickButtonMapping, nButtonID, 0x0);
VALIDATE_OFFSET(JoystickButtonMapping, mapping, 0x4);
VALIDATE_OFFSET(JoystickButtonMapping, bAnalogPressedThisFrame,
                0x8);
VALIDATE_OFFSET(JoystickButtonMapping,
                bAnalogReleasedThisFrame, 0x9);
VALIDATE_OFFSET(JoystickButtonMapping, fLastAnalogValue, 0xC);
VALIDATE_OFFSET(JoystickButtonMapping, fLastReleaseTime, 0x10);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class CHIDJoystick : public CHID {
public:
    OSArray<JoystickButtonMapping> m_Mappings; // 0x08
    CSprite2d m_Sprite;                        // 0x18
    bool m_bContextButtonActive;               // 0x20
    // 0x21..0x27 padding

    // Static (0x8BE72C).
    static bool m_bInstanceEverCreated;

    explicit CHIDJoystick(const char* name); // 0x34737C (C2)
    ~CHIDJoystick() override; // D2 0x347EB8, D0 0x347F04 (trap)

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
    bool InternalIsReleasedPositive(HIDMapping mapping) override; // 10
    bool InternalIsReleasedNegative(HIDMapping mapping) override; // 11
    bool InternalIsPressedPositive(HIDMapping mapping) override;  // 12
    bool InternalIsPressedNegative(HIDMapping mapping) override;  // 13
    bool InternalMappingIsAnalog(HIDMapping mapping) override;    // 14
    void InternalUpdate() override; // 18, empty (0x347B84)

    // New virtual.
    virtual CRect FindUVsFromMapping(const char* name,
                                     HIDMapping mapping,
                                     bool negated) = 0; // 21

    void AddMapping(int32 buttonID, HIDMapping mapping); // 0x347D54
    int32 GetButtonID(HIDMapping mapping);      // 0x347A30
    bool MappingHasButtonID(int32 buttonID);    // 0x347E20

    // Declared in DWARF, no symbol in the binary (inline in
    // the original, INFERENSI from the name).
    static bool InstanceEverCreated() {
        return m_bInstanceEverCreated;
    }
};

VALIDATE_SIZE(CHIDJoystick, 0x28);
VALIDATE_OFFSET(CHIDJoystick, m_Mappings, 0x8);
VALIDATE_OFFSET(CHIDJoystick, m_Sprite, 0x18);
VALIDATE_OFFSET(CHIDJoystick, m_bContextButtonActive, 0x20);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
