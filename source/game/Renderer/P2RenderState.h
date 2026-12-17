#pragma once

#include "RwRenderState.h" // RwRenderState / RwShadeMode /
                           // RwBlendFunction /
                           // RwTextureFilterMode / RwFogType /
                           // RwGlobals / RwRGBA / RwRaster /
                           // RwTextureAddressMode / CRGBA /
                           // RwError / RwBool (canonical)

// P2RenderState — original
// RWMBR/SDK/src/pipe/p2/p2renderstate.cpp
// (p2renderstate.h). All 5 ledger symbols of that TU
// (0x27BF1C..0x27C300) reimplemented in P2RenderState.cpp
// from the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical home of the p2renderstate.h
// layouts below (RxRenderStateFlag, RxRenderStateVector).
// Renderer/P2Core.h carries its own uint32-field copy of
// RxRenderStateVector — do not include the two headers
// together; dedupe at integration. rwPipeGlobals (bapipe.h,
// size 0x98, defaultRenderState at +0x08) is likewise
// defined in P2Core.h, so here the default vector is
// reached by byte offset from RwEngineInstance +
// _rxPipelineGlobalsOffset + 0x08.
//
// Quirks preserved (TERAMATI, details in the .cpp):
// - "Engine started" is RwGlobals.engineStatus == 3; every
//   entry point except LoadDriverState/Destroy gates on it,
//   but SetDefaultRenderStateVector null-checks first.
// - SetDefaultRenderStateVector before engine start only
//   accepts the default vector itself (initialising it to
//   the hard-coded defaults); any other pointer gets
//   RwError 0x80000018 and a nullptr return, untouched.
//   After start it copies the default over any pointer.
// - RxRenderStateVectorCreate(current != 0) whose
//   LoadDriverState returned nullptr frees the block via
//   the inlined Destroy and still returns the freed
//   pointer (unreachable in practice: LoadDriverState
//   only returns nullptr for a nullptr input).
// - LoadDriverState never queries rwRENDERSTATEFOGENABLE
//   (14), so rxRENDERSTATEFLAG_FOGENABLE is never set;
//   AddressModeV is only written when the
//   rwRENDERSTATETEXTUREADDRESS Get succeeds (then V = U);
//   every other RwRenderStateGet result is ignored.
// - Error codes: 0x80000016 null vector, 0x80000018 engine
//   not started / wrong default pointer, 0x80000013 alloc
//   failure (with the 0x30 size as _rwerror vararg).
//
// BELUM TERBUKTI: original source spellings of the error
// macros (only the _rwerror/RwErrorSet call pattern and
// codes are TERAMATI).

// p2renderstate.h:33 RxRenderStateFlag (DWARF values
// TERAMATI).
enum RxRenderStateFlag : int32 {
    rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE = 1,
    rxRENDERSTATEFLAG_ZTESTENABLE = 2,
    rxRENDERSTATEFLAG_ZWRITEENABLE = 4,
    rxRENDERSTATEFLAG_VERTEXALPHAENABLE = 8,
    rxRENDERSTATEFLAG_FOGENABLE = 16,
    rxRENDERSTATEFLAGFORCEENUMSIZEINT = 2147483647,
};

// p2renderstate.h:50 RxRenderStateVector (DWARF size 0x30,
// members TERAMATI).
struct RxRenderStateVector {
    uint32 Flags;                        // 0x00 RwUInt32
    RwShadeMode ShadeMode;               // 0x04
    RwBlendFunction SrcBlend;            // 0x08
    RwBlendFunction DestBlend;           // 0x0C
    RwRaster* TextureRaster;             // 0x10
    RwTextureAddressMode AddressModeU;   // 0x18
    RwTextureAddressMode AddressModeV;   // 0x1C
    RwTextureFilterMode FilterMode;      // 0x20
    RwRGBA BorderColor;                  // 0x24
    RwFogType FogType;                   // 0x28
    RwRGBA FogColor;                     // 0x2C
};
VALIDATE_SIZE(RxRenderStateVector, 0x30);
VALIDATE_OFFSET(RxRenderStateVector, Flags, 0x00);
VALIDATE_OFFSET(RxRenderStateVector, ShadeMode, 0x04);
VALIDATE_OFFSET(RxRenderStateVector, SrcBlend, 0x08);
VALIDATE_OFFSET(RxRenderStateVector, DestBlend, 0x0C);
VALIDATE_OFFSET(RxRenderStateVector, TextureRaster, 0x10);
VALIDATE_OFFSET(RxRenderStateVector, AddressModeU, 0x18);
VALIDATE_OFFSET(RxRenderStateVector, AddressModeV, 0x1C);
VALIDATE_OFFSET(RxRenderStateVector, FilterMode, 0x20);
VALIDATE_OFFSET(RxRenderStateVector, BorderColor, 0x24);
VALIDATE_OFFSET(RxRenderStateVector, FogType, 0x28);
VALIDATE_OFFSET(RxRenderStateVector, FogColor, 0x2C);

// Plain (unmangled) global (TERAMATI via nm/relocations).
extern "C" {
extern int32 _rxPipelineGlobalsOffset; // 0x89A778
}

// ---- p2renderstate.cpp API (addresses TERAMATI) -------------
// Engine started: *rsvp = default vector. Before start:
// only the default vector itself is accepted and
// initialised to Flags 7 / Gouraud / SrcAlpha /
// InvSrcAlpha / no raster / Wrap+Wrap / Linear / white
// border / fog none / white fog; anything else errors
// 0x80000018 and returns nullptr. Null errors 0x80000016.
RxRenderStateVector* RxRenderStateVectorSetDefaultRenderStateVector(
    RxRenderStateVector* rsvp); // 0x27BF1C
// &default vector when the engine is started, else
// RwError 0x80000018 and nullptr.
const RxRenderStateVector*
RxRenderStateVectorGetDefaultRenderStateVector(); // 0x27C014
// rwmalloc(0x30); current != 0 loads driver state, else
// copies the default vector. Engine not started errors
// 0x80000018 before allocating; alloc failure errors
// 0x80000013 with size 0x30.
RxRenderStateVector* RxRenderStateVectorCreate(
    RwBool current); // 0x27C07C
// Fills *rsvp from RwRenderStateGet calls (see quirks);
// null errors 0x80000016 and returns nullptr.
RxRenderStateVector* RxRenderStateVectorLoadDriverState(
    RxRenderStateVector* rsvp); // 0x27C16C
// rwfree(rsvp); null errors 0x80000016. No engine-status
// check.
void RxRenderStateVectorDestroy(
    RxRenderStateVector* rsvp); // 0x27C2B4
