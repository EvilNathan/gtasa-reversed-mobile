#pragma once

#include "RQRenderTarget.h" // RQRenderTarget, RQTexture,
                            // RenderQueue, target enums

// EmuRenderTarget — original RWMBR/SDK/gl2toes2/
// EmuRenderTarget.cpp. All 22 ledger free functions
// (0x24E9B4..0x24FE30) are reimplemented in
// EmuRenderTarget.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). The neighbouring
// emu_SetAltRTContrast (0x24FC04) is a separate ledger row
// (RQVector.h) and is NOT defined here.
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQVector is only forward-declared: its definitions in
//   ES2Shader.h (which also carries a minimal RenderQueue
//   that conflicts with RenderQueue.h via RQRenderTarget.h)
//   and Core/TimeCycle.h cannot be included here. The
//   grading rows are copied as 16 bytes in the .cpp.
// - contrastMult/contrastAdd are RQVector in DWARF
//   (EmuRenderTarget.cpp:30/31) but defined in the .cpp as
//   float[4] under their original symbol names for the
//   same reason; they are only passed as float* uniforms.
// - MainFree.h / MenuManager.cpp / MobileMenu.cpp /
//   LoadingScreen.cpp / EmuShader.cpp declare some of these
//   functions locally (emu_IsAltDrawing as uint8 there;
//   bool here, INFERENSI from the 0/1 return). Mangling is
//   identical either way.
// - TU globals below are defined in EmuRenderTarget.cpp
//   under their original (unmangled) symbol names.

struct RQVector; // RQVector.h, size 0x10 (see above)

// TU globals (DWARF decl lines in EmuRenderTarget.cpp).
extern bool NoRenderTarget;           // :15, 0x891010
extern RQRenderTarget* backTarget;    // :25, 0x891018
extern RQRenderTarget* hackTarget;    // :26, 0x891020
extern RQRenderTarget* shadowTarget;  // :27, 0x891028
extern bool usingGrading;             // :38, 0x891040
extern float gradeBlur;               // :39, 0x891044
extern int32 renderWidth;             // :43, 0x891048
extern int32 renderHeight;            // :44, 0x89104C
extern bool flushedSinceSwap;         // :45, 0x891050

// Scales x/width by renderWidth/OS_ScreenGetWidth and
// y/height by renderHeight/OS_ScreenGetHeight (unsigned
// division, TERAMATI) only while drawing to the alt
// target; a no-op return (no Viewport call) when
// flushedSinceSwap is set in that state. Otherwise passes
// the arguments through to RQRenderTarget::Viewport.
void emu_glViewport(int32 x, int32 y, int32 width,
                    int32 height); // 0x24E9B4
bool emu_IsAltRenderTarget();      // 0x24EA90
// GL clear bits (color 0x4000, depth 0x100, stencil 0x400)
// map to RQ flags 1/2/4; no call when none are set.
void emu_glClear(uint32 mask);     // 0x24EAC0
void emu_glClearColor(float r, float g, float b,
                      float a);    // 0x24EAFC
void emu_glClearDepth(double depth); // 0x24EB10
void emu_glClearStencil(int32 stencil); // 0x24EB20
void emu_glScissor(int32 x, int32 y, int32 width,
                   int32 height);  // 0x24EB2C, empty body
// backTarget && !NoRenderTarget && !flushedSinceSwap.
bool emu_IsAltDrawing();           // 0x24EB30
// Recreates backTarget at width/height (RGB565, high-acc
// depth), lazily creating the four custom shaders and the
// 32x32 hackTarget (RQCaps[12] only) on first use. Same
// size as current renderWidth/Height is a no-op. Zero
// width or height with an existing backTarget tears down
// shadow+back targets and zeroes renderWidth/Height;
// without one it creates a 0-size backTarget (quirk).
// NoRenderTarget still creates shaders/hackTarget but no
// backTarget (quirk).
void emu_SetAltRenderTarget(int32 width,
                            int32 height); // 0x24EB68
void emu_ClearAltRenderTarget(float r, float g,
                              float b);    // 0x24ED30
// Full-screen quad, z = gradeBlur; the bool argument is
// unused (TERAMATI quirk). Vertex before texcoord.
void SetTargetCoords(bool);        // 0x24ED9C
// backTarget/shadowTarget texture Select(0), unchecked.
void emu_SetAltTargetTexture();    // 0x24EE38
void emu_SetShadowTargetTexture(); // 0x24EE58
// Draws shadowTarget over backTarget with the shadow
// resolve shader (uniform = strength x4). Early-out after
// re-selecting backTarget when NoRenderTarget.
void emu_ResolveShadowTarget(float strength); // 0x24EE78
// hackTarget clear (RQCaps[12] only), then select
// backTarget.
void emu_BindAltRenderTarget();    // 0x24F544
// Draws backTarget to the default target with the
// contrast or grading/blur shader; sets flushedSinceSwap.
// No-op when already flushed or no backTarget.
void emu_FlushAltRenderTarget();   // 0x24F5B8
void emu_SetAltRTGrading(const RQVector& red,
                         const RQVector& green,
                         const RQVector& blue); // 0x24FCA8
void emu_SetAltBlurAmt(float amount); // 0x24FCEC
// flushedSinceSwap = true, select default target, clear
// depth (flags 2, depth 1, colour 0,0,0,0).
void emu_DropAltRenderTarget();    // 0x24FCFC
void emu_SwapAltRenderTarget();    // 0x24FD48
// Creates shadowTarget if needed (16x16 dummy under
// NoRenderTarget, else render-size sharing backTarget
// depth), selects it and clears colour to white.
void emu_BindShadowRenderTarget(); // 0x24FD78
// Deletes hack/back/shadow targets and the contrast,
// grading and shadow-resolve shaders. blurShader is NOT
// deleted or nulled (TERAMATI quirk).
void emu_ShutdownAltRenderTarget(); // 0x24FE30
