#pragma once

#include "../../core/Types.h"
#include "PostEffects.h" // RwRGBA / RwRect / RwRaster / RwOpenGLVertex / RwCamera (canonical)

// CMBlur — original in Renderer/mblur.cpp (DWARF decl
// Renderer/mblur.h:79, size 0x01, all-static). All 13 ledger
// CMBlur symbols (ctor/dtor C1/C2/D1/D2 aliases counted
// separately) reimplemented in MBlur.cpp from the arm64
// disassembly of the locked target at 0x39109C..0x391114.
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// QUIRK (TERAMATI): motion blur is compiled out on mobile —
// MotionBlurRender / OverlayRender / OverlayRenderFx / both
// CreateImmediateModeData overloads are bare `ret` (4 bytes),
// and MotionBlurOpen/MotionBlurClose unconditionally return 1
// (RwBool TRUE) without touching the camera or any static.
// Only the drunk-blur state is live: SetDrunkBlur clamps into
// Drunkness, ClearDrunkBlur also resets CTimer::ms_fTimeScale
// to 1.0f (see MBlur.cpp).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): partial CMBlur declarations exist in
// Core/GameLogic.cpp (static ClearDrunkBlur), and asm-label
// free-function declarations in Core/Camera.cpp
// (MotionBlurOpen declared void there — DWARF says RwBool;
// MotionBlurRender, Drunkness), Core/Game.cpp
// (MotionBlurClose declared void — DWARF says RwBool) and
// Peds/PlayerPed.cpp (SetDrunkBlur/ClearDrunkBlur). Replace
// with this header at integration. RwBool is also defined in
// Animation/RpAnimBlend.h; dedupe into one shared header.

using RwBool = int32; // RenderWare boolean (DWARF return type)

class CMBlur {
public:
    static bool BlurOn;              // libGTASA+0x85EBD4, init true (.data byte 1)
    static float Drunkness;          // libGTASA+0x8F2168
    static bool ms_bJustInitialised; // libGTASA+0x8F216C
    static int32 pBufVertCount;      // libGTASA+0x8F2170
    static RwRaster* pFrontBuffer;   // libGTASA+0x8F2160

    CMBlur();  // 0x39109C: pFrontBuffer = nullptr (only effect)
    ~CMBlur(); // 0x3910AC: empty

    // All static (INFERENSI: PC layout + repo call sites declare
    // them static/free with identical mangling; no `this` use in
    // any body, TERAMATI).
    static void MotionBlurRender(RwCamera* camera, uint32 red, uint32 green,
                                 uint32 blue, uint32 alpha, int32 type,
                                 uint32 intensity); // 0x3910C8: empty
    static RwBool MotionBlurOpen(RwCamera* camera); // 0x3910CC: return 1
    static RwBool MotionBlurClose();                // 0x3910B0: return 1
    static void OverlayRenderFx(RwCamera* camera,
                                RwRaster* raster); // 0x3910C4: empty
    static void SetDrunkBlur(float drunkness);     // 0x3910D4: clamp [0,1]
    static void ClearDrunkBlur();                  // 0x3910F4
    static void OverlayRender(RwCamera* camera, RwRaster* raster,
                              RwRGBA color, int32 a, int32 b); // 0x3910C0: empty
    static void CreateImmediateModeData(RwCamera* camera,
                                        RwRect* rect); // 0x3910B8: empty
    static void CreateImmediateModeData(RwCamera* camera, RwRect* rect,
                                        RwOpenGLVertex* vertices,
                                        RwRGBA color, float a, float b,
                                        float c, float d, float e,
                                        int32 f); // 0x3910BC: empty
};

// All-static class; DWARF byte_size 0x01 (TERAMATI). No instance
// members, so no VALIDATE_OFFSET applies.
VALIDATE_SIZE(CMBlur, 0x1);
