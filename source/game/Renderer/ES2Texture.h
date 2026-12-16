#pragma once

#include "RQTexture.h"

// ES2Texture — original RWMBR/SDK/rq/es2/RQES2Texture.cpp:178
// (DWARF), size 0x38, derived from RQTexture (RQTexture.h,
// size 0x30); the only own member is texID (GLuint, +0x30,
// DWARF public). All 5 ledger ES2Texture symbols
// (0x2669DC..0x266EA0: BindActiveTextures, ~ES2Texture D2/D0,
// UploadMip, Select; D1 shares D2) are reimplemented in
// ES2Texture.cpp from the arm64 disassembly of the locked
// target (SHA-256 12527bfd...). The original symbols are weak
// (W in nm); the definitions here are strong TU definitions.
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The first ctor (RQES2Texture.cpp:186,
// ES2Texture(RQTextureFormat, uint32, uint32, bool), texID = 0)
// was inline in the original and is already defined in
// RQTexture.h. The second ctor (line 189,
// ES2Texture(RQRenderTarget*, uint32, uint32)) was also inline
// (no ledger symbol, only inlined instances, e.g. at
// 0x265DD4 in RQRenderTarget::Create) and is NOT reimplemented
// here: BELUM TERBUKTI in full (the inlined form stores
// width/height, hasMips = false, texID = 0, target, and a
// format derived from the target colour type; the exact
// source expression was not pinned down).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Texture is already defined minimally at the bottom of
//   RQTexture.h (texID private there, DWARF says public; no
//   statics, no BindActiveTextures, no second ctor). This
//   header therefore reuses that definition instead of
//   redefining the class, and reaches the missing members
//   through the asm-labelled declarations in namespace
//   es2texture below (exact original mangled names). To
//   integrate cleanly: move the class definition into this
//   header (texID public, statics + BindActiveTextures +
//   second ctor as real members), delete the minimal copy
//   from RQTexture.h, and include this header where the
//   minimal copy was used (RQTexture.cpp Create,
//   RQRenderTarget.h ES2RenderTarget ctors).
// - VALIDATE_OFFSET(ES2Texture, texID, 0x30) cannot be written
//   here while texID is private in RQTexture.h; the offset is
//   DWARF TERAMATI and pinned by the size check below plus
//   the +0x30 accesses in the disassembly.

VALIDATE_SIZE(ES2Texture, 0x38);

namespace es2texture {
// Statics (DWARF public, RQES2Texture.cpp:180..182).
// Initial values TERAMATI from the locked build's .data/.bss:
// curActiveTexture = 255, boundTextures = {0xFFFFFFFF x8}
// (both .data, 0x852338/0x85233C), activeTextures = {0,0,0}
// (.bss, 0x89A1E0). Definitions are in ES2Texture.cpp.
extern uint32 curActiveTexture
    asm("_ZN10ES2Texture16curActiveTextureE");
extern uint32 boundTextures[8]
    asm("_ZN10ES2Texture13boundTexturesE");
extern uint32 activeTextures[3]
    asm("_ZN10ES2Texture14activeTexturesE");

// 0x2669DC (RQES2Texture.cpp:282). For stages 0..2: if
// activeTextures[i] is non-zero and differs from
// boundTextures[i], activate unit i (unless already current)
// and glBindTexture(GL_TEXTURE_2D, activeTextures[i]),
// recording boundTextures[i]. Quirk: only 3 of the 8 bound
// slots are ever (re)bound here, and a zero active texture
// leaves the previous binding untouched.
void BindActiveTextures()
    asm("_ZN10ES2Texture18BindActiveTexturesEv");
} // namespace es2texture
