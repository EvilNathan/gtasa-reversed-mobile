// CMotionBlurStreaks bodies, reversed from the arm64
// disassembly of the locked target (see
// MotionBlurStreaks.h). Status: reversed, NOT yet verified
// on device. TERAMATI unless marked otherwise.
//
// Canonical headers reused: Core/TimeCycle.h
// (CTimeCycle::m_CurrentColours sky-bottom channels, read
// by Render), Core/Vector.h (CVector). The per-streak
// Render and RwRenderStateSet are externals: the former is
// a separate ledger class not yet reversed, the latter is
// RenderWare (asm label = original mangled name, pattern
// from BulletTraces.cpp).

#include "MotionBlurStreaks.h"

CRegisteredMotionBlurStreak CMotionBlurStreaks::aStreaks[4];

enum RwRenderState : int32; // values passed numerically
int32 ext_RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // 0x27D668

namespace {

// bUpdated is copied/tested as raw bytes in the original
// (ldrb/strb, or+and #0xff), so a stored byte other than
// 0/1 is observable (quirk).
uint8& updatedByte(CRegisteredMotionBlurStreak& streak, int i) {
    return reinterpret_cast<uint8*>(&streak.bUpdated[i])[0];
}

void setRenderState(int32 state, uintptr_t value) {
    ext_RwRenderStateSet(static_cast<RwRenderState>(state),
                         reinterpret_cast<void*>(value));
}

} // namespace

// 0x6E41A0. Only the 4 ids are cleared (unrolled in the
// original); all other fields stay stale.
void CMotionBlurStreaks::Init() {
    for (auto& streak : aStreaks)
        streak.id = 0;
}

// 0x6E4978. First pass: a slot already holding this id is
// refreshed in place (colour, both current positions,
// bUpdated[0] = 1; bUpdated[1]/[2] keep their aged values,
// quirk). Second pass: the first free slot (id == 0) is
// claimed and its bUpdated[1]/[2] are zeroed. No match and
// no free slot: silently dropped. Registering id 0 hits
// the first free slot in the first pass, so the slot stays
// free with bUpdated[0] set and bUpdated[1]/[2] untouched
// (quirk). History positions are never written here, so a
// fresh streak renders its first segment against stale
// history once bUpdated[1] ages in (TERAMATI).
void CMotionBlurStreaks::RegisterStreak(unsigned long long id,
                                        uint8 r,
                                        uint8 g, uint8 b,
                                        uint8 a,
                                        CVector position1,
                                        CVector position2) {
    for (auto& streak : aStreaks) {
        if (streak.id != id)
            continue;
        streak.colour.r = r;
        streak.colour.g = g;
        streak.colour.b = b;
        streak.colour.a = a;
        streak.aPosition1[0] = position1;
        streak.aPosition2[0] = position2;
        updatedByte(streak, 0) = 1;
        return;
    }
    for (auto& streak : aStreaks) {
        if (streak.id != 0)
            continue;
        streak.id = id;
        streak.colour.r = r;
        streak.colour.g = g;
        streak.colour.b = b;
        streak.colour.a = a;
        streak.aPosition1[0] = position1;
        streak.aPosition2[0] = position2;
        updatedByte(streak, 0) = 1;
        updatedByte(streak, 1) = 0;
        updatedByte(streak, 2) = 0;
        return;
    }
}

// 0x6E4B48. Per active streak (id != 0; free slots are
// skipped untouched), the inlined
// CRegisteredMotionBlurStreak::Update: both endpoint
// histories shift one step older, bUpdated ages the same
// way with bUpdated[0] cleared, and if neither of the two
// younger bytes was set the streak expires (id = 0) --
// after the shift, so the final Update still moves the
// history. A streak therefore lives through two Updates
// after its last RegisterStreak (TERAMATI).
void CMotionBlurStreaks::Update() {
    for (auto& streak : aStreaks) {
        if (!streak.id)
            continue;
        streak.aPosition1[2] = streak.aPosition1[1];
        streak.aPosition1[1] = streak.aPosition1[0];
        streak.aPosition2[2] = streak.aPosition2[1];
        streak.aPosition2[1] = streak.aPosition2[0];
        const uint8 wasUpdated0 = updatedByte(streak, 0);
        const uint8 wasUpdated1 = updatedByte(streak, 1);
        updatedByte(streak, 2) = wasUpdated1;
        updatedByte(streak, 1) = wasUpdated0;
        updatedByte(streak, 0) = 0;
        if (!((wasUpdated0 | wasUpdated1) & 0xFF))
            streak.id = 0;
    }
}

// 0x6E5180. For each active streak, in slot order, the
// out-of-line CRegisteredMotionBlurStreak::Render. The
// render states are set once, lazily, before the first
// active streak (nothing active: no state calls at all),
// and only zWrite/vertexAlpha are reset afterwards; fog,
// blend and texture states stay as set (quirk). State
// numbers/values TERAMATI; names per
// Renderer/PostEffects.h (1 textureRaster, 8 zWrite,
// 10 blendSrc, 11 blendDst, 12 vertexAlpha, 14 fogEnable)
// except 15 fogColour (INFERENSI, not in that enum). The
// fog colour is 0xFF000000 | skyBottomR<<16 | G<<8 | B
// with the uint16 channels unmasked (spill quirk, see
// header).
void CMotionBlurStreaks::Render() {
    bool anyRendered = false;
    for (auto& streak : aStreaks) {
        if (!streak.id)
            continue;
        if (!anyRendered) {
            setRenderState(8, 0);
            setRenderState(12, 1);
            setRenderState(14, 1);
            const CColourSet& colours =
                CTimeCycle::m_CurrentColours;
            const uintptr_t fogColour =
                uintptr_t(0xFF000000u) |
                (uintptr_t(colours.m_nSkyBottomRed) << 16) |
                (uintptr_t(colours.m_nSkyBottomGreen) << 8) |
                uintptr_t(colours.m_nSkyBottomBlue);
            setRenderState(15, fogColour);
            setRenderState(10, 5);
            setRenderState(11, 6);
            setRenderState(1, 0);
        }
        streak.Render();
        anyRendered = true;
    }
    if (anyRendered) {
        setRenderState(8, 1);
        setRenderState(12, 0);
    }
}
