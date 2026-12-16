#include "WidgetButtonHorn.h"

#include <cstring>

// CWidgetButtonHorn, reversed from libGTASA.so arm64
// 0x375CD8..0x375EBC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace ext { // external symbols, original mangled names
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs, float&,
// float&, float&, float&) 0x37182C; the enum type cannot be
// named here (see header note), ids are TouchInterface.h
// WidgetPositionIDs values (TERAMATI).
void GetWidgetPosition(int32 id, float& x, float& y, float& sx,
                       float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
// CTheScripts::pActiveScripts (0x9A2028); the script name is a
// char array at +0x10 (TERAMATI, see Scripts/TheScripts.h).
extern void* pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
} // namespace ext

// File-static rhythm state (TERAMATI: _ZL7bRhythm at
// 0x8D8EB8, _ZL10bOldRhythm at 0x8D8EBC, 1 byte each).
// bRhythm is written by Update() from the active script name
// and read by SetupPositionAndScale()/the ctor; whether any
// other TU reads it is BELUM TERBUKTI (it is file-static, so
// no other TU can name it).
static bool bRhythm;
static bool bOldRhythm;

namespace {
// WidgetPositionIDs (TouchInterface.h, TERAMATI).
enum {
    WIDGET_POSITION_HORN = 7,
    WIDGET_POSITION_HORN_ALT = 8,
};
} // namespace

// 0x375CD8. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 0 (the base
// forces CIRCULAR|PRESERVE_ASPECT on top, TERAMATI) and the
// mapping to HID_MAPPING_HORN (11, TERAMATI). The original
// then runs the SetupPositionAndScale body inlined (no call
// to 0x375D5C, TERAMATI), overwriting the origin/scale the
// base just took from pos (quirk kept).
CWidgetButtonHorn::CWidgetButtonHorn(char const* textureName,
                                     WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 0,
                    HID_MAPPING_HORN) {
    SetupPositionAndScale();
}

// 0x375D5C. Origin/scale come from the horn widget position,
// or the alternate horn position while bRhythm (TERAMATI).
// The locals are zero-initialised before the fetch, so a
// fetch that writes nothing zeroes origin/scale (TERAMATI).
void CWidgetButtonHorn::SetupPositionAndScale() {
    float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f;
    ext::GetWidgetPosition(bRhythm ? WIDGET_POSITION_HORN_ALT
                                   : WIDGET_POSITION_HORN,
                           x, y, sx, sy);
    m_fOriginX = x;
    m_fOriginY = y;
    m_fScaleX = sx;
    m_fScaleY = sy;
}

// 0x375DC0. Base update, then bRhythm tracks whether the
// active script is "lowgame" (name at pActiveScripts+0x10,
// TERAMATI). Only when that flips against bOldRhythm is the
// position refetched (alternate horn position for "lowgame",
// plain horn otherwise, TERAMATI); bOldRhythm is then synced
// either way. Quirks kept: bRhythm is rewritten every frame
// even when unchanged, no refetch happens while unchanged
// even if origin/scale are stale, and pActiveScripts is
// dereferenced with no null check (TERAMATI).
void CWidgetButtonHorn::Update() {
    CWidgetButton::Update();
    bool rhythm = std::strcmp(
                      static_cast<char*>(ext::pActiveScripts) +
                          0x10,
                      "lowgame") == 0;
    bool oldRhythm = bOldRhythm;
    bRhythm = rhythm;
    if (rhythm != oldRhythm) {
        float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f;
        ext::GetWidgetPosition(rhythm ? WIDGET_POSITION_HORN_ALT
                                      : WIDGET_POSITION_HORN,
                               x, y, sx, sy);
        m_fOriginX = x;
        m_fOriginY = y;
        m_fScaleX = sx;
        m_fScaleY = sy;
    }
    bOldRhythm = bRhythm;
}
