#pragma once

#include "Glass.h"         // canonical CFallingGlassPane / CGlass layout
#include "../Fx/Fx.h"      // Fx_c::AddGlass, RwRGBA, g_fx
#include "../Maths/Maths.h" // CrossProduct, operator*(CMatrix, CVector)

// GlassFree2 — CFallingGlassPane::Update / Render, the separate
// ledger class Renderer/glass.cpp left unmapped by the CGlass
// batch (Glass.h carries the canonical layout + declarations).
// Reimplemented in GlassFree2.cpp from the arm64 disassembly +
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs arm64-v8a copy in samptest).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF line info / disassembly / relocations / .rodata) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Renderer/RGBA.h (canonical CRGBA via Sprite2d.h) cannot be
//   included next to Glass.h (CRect/CVector2D redefinitions), so
//   CRGBA is declared minimally below with the original mangled
//   ctor name; dedupe when integrating. Its bytes are passed to
//   Fx_c::AddGlass as RwRGBA& by reinterpret_cast, exactly as
//   the original does (TERAMATI: CRGBA ctor at 0x6C5998 fills
//   the stack slot AddGlass reads as RwRGBA).
// - CAudioEngine is likewise declared minimally (only the one
//   method called); TheCamera / CTimer statics / the temp
//   buffers are reached through asm-label externals in the .cpp,
//   as in Glass.cpp.
//
// Quirks preserved (TERAMATI):
// - Update: unsigned time compare (a pane whose activation time
//   wrapped into the past runs immediately); windscreen panes
//   translate at full speed and fall slower (gravity 0.01 vs
//   0.02 per time step, .rodata table indexed by the raw
//   bWindScreen byte — a value > 1 would read past it); the
//   spin CrossProduct(Spin, column) added to each basis column
//   is NOT scaled by the time step; ground hit is tz < GroundZ
//   (strict), deactivates before the audio event, reports at
//   (tx, ty, GroundZ), and only non-windscreen panes spawn the
//   4 AddGlass debris (size rand()*2^-31*0.04 + 0.02, colour
//   255/255/255/32, count 1 each).
// - Render: no Active/TimeOfActivation early-out (CGlass::Render
//   gates on Active; a not-yet-active pane still draws, with
//   the fade term clamped to 0 before activation, ramping
//   age/500, full after 500 ms — signed age, so a wrapped
//   clock reads as not-yet-active); the highlight alpha is the
//   inlined CalcAlphaWithNormal value truncated to int, then
//   scaled, then truncated again, and windscreen panes clamp
//   it to 0x40 with an UNSIGNED compare (a negative alpha
//   would clamp too). Temp-buffer flush thresholds leave room
//   for exactly this pane (flush if indices > cap-8 or
//   vertices >= cap-4, checked before writing). Vertex normals
//   (+0x0C..0x17 of the 0x24 stride) are never written.
//   Highlight UVs are fixed (0.5/0.6); shattered UVs are the
//   triangle table * 4 * ScaleShatteredTexture, shattered
//   indices are relative to vertex base 0x400, and the
//   shattered alpha (140 within 30 units of the camera, then
//   ((dist-30)*-4)/40*140+140) is never clamped below.

// CRGBA (Renderer/color.h, size 0x4, DWARF; ctor 0x6C5998,
// reversed in Renderer/RGBA.cpp). Minimal declaration, see
// conflict note above.
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, g, 0x1);
VALIDATE_OFFSET(CRGBA, b, 0x2);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CAudioEngine — only the method Update calls (0x49B378,
// reversed in Audio/AudioEngine.cpp); AudioEngine itself is
// reached through an asm-label external in GlassFree2.cpp.
class CAudioEngine {
public:
    void ReportGlassCollisionEvent(int32 event, CVector& pos);
};

// CFallingGlassPane::Update 0x6D036C (size 564, DWARF
// glass.cpp:178) and ::Render 0x6D06F0 (size 1520, DWARF
// glass.cpp:551) are declared in Glass.h and defined in
// GlassFree2.cpp. Layout pins live in Glass.h.
