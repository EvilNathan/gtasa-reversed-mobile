#include "WidgetButtonMissionCancel.h"

#include <cstring>

// CWidgetButtonMissionCancel, reversed from libGTASA.so arm64
// 0x375FF8..0x3761B4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline. GetName/destructor are inline
// in the header, as in the original (weak symbols only).

namespace ext { // external symbols, original mangled names
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs,
// float&, float&, float&, float&) 0x37182C; the enum type
// cannot be named here (see header note), ids are
// TouchInterface.h WidgetPositionIDs values (TERAMATI).
void GetWidgetPosition(int32 id, float& x, float& y, float& sx,
                       float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");

// CTheScripts::pActiveScripts (0x9A2028, reversed in
// Scripts/TheScripts.cpp); the running script's name is a
// char array at +0x10 (TERAMATI here and in TheScripts).
extern void* pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
} // namespace ext

// 0x375FF8. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1) and widget flags to 0x2C00 =
// WIDGET_FLAG_ALT_INPUT_BACK (8192) | 2048 | 1024, both
// TERAMATI immediates; bits 1024/2048 have no named constant
// in this TU's DWARF (BELUM TERBUKTI what they mean;
// CWidgetButton's ctor also forces CIRCULAR|PRESERVE_ASPECT
// on top). The mapping is the caller's, passed through
// (TERAMATI), unlike most sibling buttons. No fill sprite
// is set (TERAMATI).
CWidgetButtonMissionCancel::CWidgetButtonMissionCancel(
    char const* textureName, WidgetPosition const& pos,
    HIDMapping mapping)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    WIDGET_FLAG_ALT_INPUT_BACK | 2048u | 1024u,
                    mapping) {}

// 0x376038. Base update, then origin/scale are overwritten
// from WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL
// (38) and the sprite is reset to "hud_x" every frame
// (TERAMATI, in that order). If a script is active and its
// name is "bball", "bbchal" or "shrange", the sprite is
// instead reset to "hud_drop_jetpack" (TERAMATI strings).
// Quirks kept exactly as disassembled:
// - pActiveScripts is reloaded after the second SetTexture
//   and null-checked again, so a script change during
//   SetTexture is honoured by the final check (TERAMATI).
// - When no name matches, control still falls into the
//   final "shrange" strcmp a second time (redundant unless
//   the script changed, which it cannot on that path).
// - The final reposition (only when the final name is
//   "shrange") tail-calls GetWidgetPosition with w0 never
//   reloaded: it still holds the strcmp result, i.e. id 0
//   (WIDGET_POSITION_ENTER_CAR) on that path, NOT
//   WIDGET_POSITION_MISSION_CANCEL_ALT (39) (TERAMATI
//   register flow; whether 39 was intended is BELUM
//   TERBUKTI). Origin/scale members are passed by reference
//   directly, as in the first call.
void CWidgetButtonMissionCancel::Update() {
    CWidgetButton::Update();
    // WidgetPositionIDs (TouchInterface.h, TERAMATI).
    enum {
        WIDGET_POSITION_ENTER_CAR = 0,
        WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL = 38,
    };
    ext::GetWidgetPosition(
        WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL,
        m_fOriginX, m_fOriginY, m_fScaleX, m_fScaleY);
    SetTexture(m_Sprite, const_cast<char*>("hud_x"), false);

    void* script = ext::pActiveScripts;
    if (!script)
        return;
    char const* name = static_cast<char const*>(script) + 0x10;
    if (std::strcmp(name, "bball") != 0 &&
        std::strcmp(name, "bbchal") != 0 &&
        std::strcmp(name, "shrange") != 0) {
        // Redundant second "shrange" check (quirk, above).
        if (std::strcmp(name, "shrange") == 0)
            ext::GetWidgetPosition(WIDGET_POSITION_ENTER_CAR,
                                   m_fOriginX, m_fOriginY,
                                   m_fScaleX, m_fScaleY);
        return;
    }

    SetTexture(m_Sprite, const_cast<char*>("hud_drop_jetpack"),
               false);
    script = ext::pActiveScripts;
    if (!script)
        return;
    name = static_cast<char const*>(script) + 0x10;
    if (std::strcmp(name, "shrange") == 0)
        ext::GetWidgetPosition(WIDGET_POSITION_ENTER_CAR,
                               m_fOriginX, m_fOriginY, m_fScaleX,
                               m_fScaleY);
}
