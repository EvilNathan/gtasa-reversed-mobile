#pragma once

#include "../../core/Types.h"

// MiscEmuFree — 6 ledger free functions, each the sole
// remaining row of its original file, reimplemented in
// MiscEmuFree.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...):
//   emu_glReadPixels       EmuBufferReading.cpp:11 0x247E98
//   emu_glEnd              emutypebuffer.h (inlined
//                          EmuTypeBuffer::GetNum),
//                          EmuImmRendering.cpp:187 0x248734
//   SetLightToTypeIndex    emulight.h (inlined
//                          EmuLight::GetType),
//                          EmuLighting.cpp:70      0x24CEA8
//   emu_glGetError         EmuMisc.cpp:12          0x24E36C
//   emu_Shutdown           ImplInternal.cpp:36     0x252D08
//   RpSkinGetOpenGLPipeline skinplatform.cpp:58    0x25CAE4
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (disassembly/DWARF/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - EmuLight (canonical EmuLighting.h), ImmArrays
//   (EmuImmRendering.h), EmuShader::AssignShader
//   (EmuShader.h), emu_glEndInternal (EmuImmRendering.h),
//   emu_ShutdownShaders (ImplShader.h) and
//   emu_ShutdownImm (EmuImmRendering.h) cannot be included
//   in the .cpp: those headers pull ES2Shader.h, whose
//   minimal RenderQueue redefines the canonical
//   RenderQueue.h this TU needs for the queue layout.
//   The .cpp mirrors only the TERAMATI field offsets and
//   asm-labels the externals; drop the mirrors once the
//   minimal RenderQueue is removed. RenderQueue.h,
//   RpSkin.h and EmuRenderTarget.h ARE included (canonical
//   queue layout, SkinGlobals/_rpSkinGlobals, alt-target
//   functions).
// - NodeOpenGLSubmitNoLight.h declares emu_glEnd itself;
//   compatible, can include this header instead.
// - tests/collision_stubs.cpp weak-stubs emu_glEnd,
//   emu_glReadPixels and SetLightToTypeIndex; the strong
//   definitions here win at link time.

// stubbedgl.h typedef (DWARF); identical alias to
// ArrayState.h's, redeclaration is legal.
using GLenum = uint32;

struct EmuLight;   // canonical layout: EmuLighting.h
struct RxPipeline; // canonical layout: RpSkin.h/P2Core.h
enum RpSkinType : int32; // canonical: RpSkin.h (skin.h)

// 0x247E98. Flushes the alt render target first when
// emu_IsAltDrawing(), flushes renderQueue, enqueues
// {rqReadPixels (45), x, y, width, height, pixels}
// (28 bytes) through the inlined RenderQueue push
// (QueueCommand/QueueData/ApplyQueued, RenderQueue.h:
// 107..209), then flushes renderQueue again
// unconditionally. Quirks: format/type are dropped, never
// queued; no null/bounds check on renderQueue or queue
// space (a full queue is written past queueEnd and only
// flushed afterwards); the pixels pointer is stored
// possibly unaligned (4-byte-aligned cursor). Parameter
// names INFERENSI from the GL signature (DWARF carries
// none).
void emu_glReadPixels(int32 x, int32 y, int32 width,
                      int32 height, uint32 format,
                      uint32 type, void* pixels);

// 0x248734. Derives shader/emulator state flags from the
// immediate arrays (Imm, EmuImmRendering.cpp), calls
// EmuShader::AssignShader(normal present), then tail-calls
// emu_glEndInternal. Flag bit meanings BELUM TERBUKTI.
// Quirks: with no texCoords only bit 0x40000 is cleared
// (0x20000 survives, unlike ArrayState::SetupDrawState);
// the texCoord format test is format != 0 (VAF_Float),
// not VAF_Short as in SetupDrawState; bits 0x180 are
// always cleared; AssignShader's argument ignores the
// normal format. GetNum() = used/stride (signed), and a
// zero stride counts as empty.
void emu_glEnd();

// 0x24CEA8. AssignedLights[light->GetType()][index] =
// light, GetType inlined: position.w (0x40) == 0 ->
// ELT_DIRECTIONAL (0), else spotCutoff (0x58) < 180.0f ->
// ELT_SPOT (2), else ELT_POINT (1); a NaN cutoff or
// position.w classifies as not-directional/point. No
// null or index bounds check (quirk).
void SetLightToTypeIndex(EmuLight* light, uint32 index);

// 0x24E36C. Always returns 0 (GL_NO_ERROR), whatever
// happened before (quirk).
GLenum emu_glGetError();

// 0x252D08. emu_ShutdownShaders(), then
// emu_ShutdownAltRenderTarget(), then tail-call
// emu_ShutdownImm(). Nothing else.
void emu_Shutdown();

// 0x25CAE4, unmangled C symbol. Returns
// _rpSkinGlobals.platform.pipelines[type - 1] (computed
// as *(RxPipeline**)((char*)&_rpSkinGlobals + 0x30 +
// type*8)): rpSKINTYPEGENERIC (1) -> pipelines[0],
// rpSKINTYPEMATFX (2) -> pipelines[1], rpSKINTYPETOON
// (3) -> pipelines[2]. No bounds check: type 0 reads the
// module fields at +0x30 as a pointer (quirk). Parameter
// type INFERENSI (DWARF carries no parameter; the enum
// values match the -1 offset).
extern "C" RxPipeline* RpSkinGetOpenGLPipeline(
    RpSkinType type);
