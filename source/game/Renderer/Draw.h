#pragma once

#include "../../core/Types.h"

// CDraw — original in Renderer/Draw.cpp (DWARF decl
// Renderer/Draw.h:22, size 0x01, all-static). Both ledger CDraw
// functions reimplemented in Draw.cpp from the arm64 disassembly
// of the locked target at 0x6C9C88..0x6C9D0C.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical definition. Integration conflicts
// (dedupe when integrating, do not edit those files from here):
// - Core/Entity.cpp, Renderer/Sprite.cpp and Renderer/Occlusion.cpp
//   each declare a minimal local CDraw with public statics; the
//   originals below are protected (DWARF), so those TUs cannot
//   just include this header without an access change.
// - Core/Camera.cpp, Core/Cam.cpp, Core/PathFind.cpp, Core/Game.cpp,
//   Renderer/3dMarkers.cpp, Renderer/Clouds.cpp, Renderer/Coronas.cpp,
//   HUD/WidgetPlayerInfo.cpp and HUD/PlayerCrossHair.cpp reach the
//   statics / SetFOV through asm-labelled externs instead.
// - tests/test_camera.cpp and tests/test_entity.cpp weak-stub
//   CDraw statics/SetFOV; the strong definitions in Draw.cpp win.
//
// Quirks (TERAMATI):
// - SetFOV ignores its bool parameter entirely.
// - CalculateAspectRatio zeroes ms_fAspectRatio (integer store)
//   before querying the screen size, then stores and also returns
//   width/height as float (unsigned conversion of both).
//
// BELUM TERBUKTI: any further declarations the original header may
// have had between the Fade* statics (line 35) and SetFOV
// (line 52); no other CDraw symbols exist in the target.

class CDraw {
protected:
    static float ms_fNearClipZ;   // 0xCC7EF4, Draw.h:25
    static float ms_fFarClipZ;    // 0xCC7EF8, Draw.h:26
    static float ms_fLODDistance; // 0xCC7EFC, Draw.h:27
    static float ms_fFOV;         // 0x88E6BC, Draw.h:28, init 45.0f
    static float ms_fAspectRatio; // 0xCC7F00, Draw.h:29
    static int32 Drawn;           // 0xCC7F04, Draw.h:30
    static int32 NotDrawn;        // 0xCC7F08, Draw.h:31

public:
    static uint8 FadeRed;   // 0xCC7F0C, Draw.h:34
    static uint8 FadeGreen; // 0xCC7F0D, Draw.h:34
    static uint8 FadeBlue;  // 0xCC7F0E, Draw.h:34
    static uint8 FadeValue; // 0xCC7F0F, Draw.h:35

    // 0x6C9C88, Draw.h:52. The bool is unused (TERAMATI).
    static void SetFOV(float fov, bool);
    // 0x6C9CC8, Draw.h:54. Returns the ratio it stores.
    static float CalculateAspectRatio();
};

VALIDATE_SIZE(CDraw, 0x1);
