#pragma once

#include "../../core/Types.h"

// RQES2MiscFree — the 6 free functions of the original
// RWMBR/SDK/rq/es2/RQES2Misc.cpp (0x261154..0x26151C; the
// rqReadPixels handler between RQGetRenderer and
// rqSwapBuffers belongs to another TU/ledger file).
// Reimplemented in RQES2MiscFree.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - This TU defines RQCaps/RQMaxBones/rqVendor/rqRenderer;
//   the many extern declarations elsewhere (RenderQueueFree.h,
//   RQES2Texture.h, SkinMBR.h, asm-labelled uint8[] copies)
//   link to these definitions. SkinMBR.h's RQMaxBones and
//   the bool[16] RQCaps declarations are type-identical.
// - ES2InitTextures is declared canonically in
//   RQES2Texture.h and defined in RQES2Texture.cpp; it is
//   reached here by asm label to avoid that header's chain.

// RQEnums.h:48 (DWARF). Enumerator order is INFERENSI from
// the .debug_str order; every index below is TERAMATI from
// the rqInit stores (0 Depth24 .. 14 SlowGPU; 9 VertexState
// is only cleared, 15 PS3 never touched by this TU).
enum RQCapability : int32 {
    RQC_Depth24 = 0,
    RQC_PackedDepthStencil = 1,
    RQC_NonLinearZ = 2,
    RQC_DXT = 3,
    RQC_ATC = 4,
    RQC_PVR = 5,
    RQC_RenderRGBA8 = 6,
    RQC_Aniso = 7,
    RQC_LowMemory = 8,
    RQC_VertexState = 9,
    RQC_BinningControl = 10,
    RQC_AlphaTest = 11,
    RQC_IsAdreno320 = 12,
    RQC_IsMali = 13,
    RQC_SlowGPU = 14,
    RQC_PS3 = 15,
    RQC_MAXCAP = 16,
};

// TU globals (DWARF decl lines 10/11/13/14), plain symbols.
// Defined in RQES2MiscFree.cpp.
extern bool RQCaps[16];        // 0x896130, bool[16]
extern int32 RQMaxBones;       // 0x896140, int
extern const char* rqVendor;   // 0x896148
extern const char* rqRenderer; // 0x896150
static_assert(sizeof(RQCaps) == 0x10, "RQCaps size");
static_assert(sizeof(RQMaxBones) == 0x04, "RQMaxBones size");

// 0x261154, RQES2Misc.cpp:16. p is never read or advanced
// (quirk kept). glGetError() result discarded,
// glFrontFace(GL_CW 0x901), rqVendor/rqRenderer =
// strdup(glGetString(GL_VENDOR/GL_RENDERER)), then the
// GL_EXTENSIONS string is probed with strstr (renderer
// with strcmp/strstr) raising RQCaps bits: IsAdreno320 on
// exact "Adreno (TM) 320" or ATC support, Depth24,
// PackedDepthStencil, NonLinearZ, DXT (dxt1 or s3tc), ATC,
// PVR, RenderRGBA8, Aniso, AlphaTest; BinningControl also
// calls glHint(0x8FB0, 0x8FB1). IsMali is raised when none
// of DXT/ATC/PVR is present (PVR bit read back if the
// extension is absent, so a stale bit counts: quirk kept).
// OS_SystemChip() <= 1 (unsigned) raises LowMemory +
// SlowGPU; ATC + renderer containing "225" or PVR +
// renderer containing "540" raises SlowGPU. Caps are never
// cleared first except VertexState = false, so re-init
// only ORs bits in and leaks the old vendor/renderer
// strings (quirks kept). RQMaxBones =
// min((GL_MAX_VERTEX_UNIFORM_VECTORS - 32) / 3, 128) with
// the query buffer pre-seeded to 128. glPolygonOffset is
// (-0.15625f, -0.015625f) when Depth24 && !PVR && !IsMali,
// else (-10, -1). Ends with ES2InitTextures(). No null
// checks on the GL strings (quirk kept).
void RQ_Command_rqInit(char*& p);

// 0x261470, RQES2Misc.cpp:138. free(rqVendor) then
// free(rqRenderer) (tail call). p untouched, pointers not
// nulled (quirks kept).
void RQ_Command_rqShutdown(char*& p);

// 0x26149C, RQES2Misc.cpp:143. Returns rqVendor as-is.
const char* RQGetVendor();
// 0x2614AC, RQES2Misc.cpp:147. Returns rqRenderer as-is.
const char* RQGetRenderer();

// 0x26150C, RQES2Misc.cpp:162. Tail call to
// OS_ScreenSwapBuffers(); p untouched (quirk kept).
void RQ_Command_rqSwapBuffers(char*& p);

// 0x261510, RQES2Misc.cpp:167. glHint(0x8192, 0x1100)
// only; p (and any marker payload) untouched (quirk kept).
void RQ_Command_rqDebugMarker(char*& p);
