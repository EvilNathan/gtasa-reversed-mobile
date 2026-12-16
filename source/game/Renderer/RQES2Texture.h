#pragma once

#include "../../core/Types.h"
#include "ES2Texture.h"          // ES2Texture, es2texture statics
#include "ES2TextureContainer.h" // ES2TextureContainer (pool)
#include "RQRenderTarget.h"      // RQRenderTarget / ES2RenderTarget

// RQES2Texture free functions -- original
// RWMBR/SDK/rq/es2/RQES2Texture.cpp. The 14 ledger free
// functions of that TU that were still unmapped
// (0x265384..0x2668A0: ES2InitTextures, ES2BindActiveTextures
// and the 12 RQ_Command_* handlers below) are reimplemented
// in RQES2Texture.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). The class members of
// the same TU were already reversed in their own TUs
// (ES2ResourceContainer, ES2TextureContainer, ES2Texture,
// RQTexture::Create/Delete, RQRenderTarget::Create/Select/
// Delete) and are reused, not duplicated. Status: reversed,
// NOT yet verified on device (verified only by Farhan after
// a real-device test). Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// TU globals defined in RQES2Texture.cpp (DWARF decl lines
// TERAMATI): es2TexPool (line 123, 0x89A1C0), formatTable
// (line 433, 0x85235C), ES2RenderTarget::backBuffer
// (0x85248C, initial -1 in .data). The file-local
// currentTarget (line 719, 0x89A1F0), curClearColor
// (line 784, RQVector in DWARF, .bss zero), curClearDepth
// (line 785, initial -1.0f) and curClearStencil (line 786,
// initial -1) stay file-local in the .cpp.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Texture.cpp declares es2TexPool as a bare char and
//   tests/collision_stubs.cpp has a weak es2TexPool stub;
//   the real ES2TextureContainer object is now defined here
//   (strong), so the weak stub loses and ES2Texture.cpp can
//   switch to this header.
// - RQRenderTarget.h declares ES2RenderTarget::backBuffer
//   as external; it is defined in RQES2Texture.cpp now.
// - ES2Texture::texID (+0x30) and the RQRenderTarget members
//   are private/protected in the canonical headers (DWARF:
//   texID public), so the .cpp reaches texID by offset, the
//   same workaround ES2Texture.h / RQRenderTarget.h note.
// - RQCaps is declared bool[16] here (DWARF, as in
//   RenderQueueFree.h); other TUs declare it uint8[] through
//   asm labels in namespaces, which link to the same symbol.

// ES2TexFormatInfo (RQES2Texture.cpp:426, DWARF), size 0x10.
// Layout TERAMATI from DWARF size + the rqTextureMip loads
// and the .data initialisers at 0x85235C; member names are
// INFERENSI. glFormat (+0x08) is passed as both the internal
// format and the format of glTexImage2D; glType (+0x0C) is
// its type for uncompressed formats and the compressed
// internal format for compressed ones (TERAMATI).
struct ES2TexFormatInfo {
    RQTextureFormat format; // 0x00, == table index
    bool compressed;        // 0x04 (pad 0x05..0x07)
    uint32 glFormat;        // 0x08, GLenum
    uint32 glType;          // 0x0C, GLenum
};
VALIDATE_SIZE(ES2TexFormatInfo, 0x10);
VALIDATE_OFFSET(ES2TexFormatInfo, format, 0x00);
VALIDATE_OFFSET(ES2TexFormatInfo, compressed, 0x04);
VALIDATE_OFFSET(ES2TexFormatInfo, glFormat, 0x08);
VALIDATE_OFFSET(ES2TexFormatInfo, glType, 0x0C);

// One entry per RQTextureFormat (TF_RGBA_8888..TF_ETC1),
// initial values TERAMATI from .data. Indexed unchecked by
// rqTextureMip (quirk: an out-of-range format reads past
// the table).
extern ES2TexFormatInfo formatTable[19]; // 0x85235C

// The pooled-texture container (maxUnusedSize starts 0 from
// the ES2TextureContainer ctor; ES2InitTextures raises it).
extern ES2TextureContainer es2TexPool; // 0x89A1C0

// Capability flags (defined in an unreversed TU, 0x896130).
// Indices used here TERAMATI: 0/2 = depth24 variants, 3 =
// DXT, 4 = ATC, 6 = RGBA8 renderbuffer, 7 = aniso (names
// INFERENSI from the branches they gate).
extern bool RQCaps[16];

// 0x265384. es2TexPool.maxUnusedSize = IsLowSpecDevice()
// ? 0x100000 : 0x400000 (only bit 0 of the result tested).
void ES2InitTextures();
// 0x265434. Tail call to ES2Texture::BindActiveTextures().
void ES2BindActiveTextures();

// Command handlers: each consumes its payload from p (char*&
// cursor into the queue stream, already past the opcode) and
// advances p past it, except rqCleanup which does not touch
// p at all (quirk TERAMATI). Payload layouts TERAMATI from
// the loads. No null/bounds checks beyond those noted.

// 0x2653B4. No payload, p untouched: es2TexPool.Cleanup()
// (inlined in the original; curSize zeroed first, pooled
// ids DeleteResource'd in array order).
void RQ_Command_rqCleanup(char*& p);
// 0x26567C. {ES2Texture*}: texID = es2TexPool.GetResource(
// GetTextureSize(width, height, format)) (inlined), or
// glGenTextures when the pool returns 0; then bind on unit
// 5, LINEAR min/mag, CLAMP wraps, aniso 2.0 if RQCaps[7].
void RQ_Command_rqInitTexture(char*& p);
// 0x26580C. {RQTexture*}: delete tex if non-null (virtual
// deleting destructor).
void RQ_Command_rqDeleteTexture(char*& p);
// 0x265860. {ES2Texture*, int32 mode}: bind on unit 5, set
// MIN_FILTER from mode (0 LINEAR, 1 LINEAR_MIPMAP_NEAREST,
// 2 LINEAR_MIPMAP_LINEAR; any other mode returns after the
// bind, quirk), then MAG_FILTER LINEAR.
void RQ_Command_rqTextureMipMode(char*& p);
// 0x26593C. {ES2Texture*, int32 mode}: bind on unit 5, set
// aniso 2.0 (mode 0) / 4.0 (mode 1); other modes return
// after the bind (quirk). RQCaps[7] is NOT checked here.
void RQ_Command_rqTextureAniso(char*& p);
// 0x2659E8. {ES2Texture*, int32 xWrap, int32 yWrap}: bind
// on unit 5, WRAP_S/WRAP_T = REPEAT (0) / CLAMP (1); other
// values skip that axis only (quirk).
void RQ_Command_rqTextureWrap(char*& p);
// 0x265AD4. {ES2Texture*, uint32 mip, uint32 size, uint32
// marker, pad to 8, data}: marker != 0 means size bytes
// inline (p advances align8(size)), marker == 0 means a
// data pointer follows (p advances 8). Binds on unit 5 and
// uploads mip level `mip` at max(dim >> mip, 1) per axis
// (shift count masked to 5 bits by the hardware, quirk).
// Uncompressed: glTexImage2D. Compressed DXT with RQCaps[4]
// is ATC-converted in place first (DXT1A returns a fresh
// buffer, freed after upload, size doubled); compressed
// DXT with neither RQCaps[3] nor RQCaps[4] goes through
// wrapped_glCompressedTexImage2D; everything else goes to
// glCompressedTexImage2D, with the size recomputed only
// for internal format 0x8C02 (PVR 4bpp RGBA, quirk).
void RQ_Command_rqTextureMip(char*& p);
// 0x2663F8. {ES2RenderTarget*}: create depth renderbuffer
// (unless sharedDepth or depthType == 0; storage format by
// depthType/RQCaps, other depthTypes gen+bind but skip
// storage, quirk), colour renderbuffer, framebuffer,
// attach colour + depth (shared depth attached even when
// its buffer is 0), glGenTextures over texID unchecked,
// bind on unit 5 with LINEAR/CLAMP, glTexImage2D RGB(A),
// attach texture, check status (ignored), glClear colour,
// restore the previously bound framebuffer. backBuffer is
// latched from GL_FRAMEBUFFER_BINDING first if still -1.
void RQ_Command_rqTargetCreate(char*& p);
// 0x26669C. {ES2RenderTarget*}: currentTarget = target;
// bind its framebuffer + viewport to its texture size, or
// for nullptr bind backBuffer (latched if -1) + viewport
// to OS_ScreenGetWidth/Height.
void RQ_Command_rqTargetSelect(char*& p);
// 0x266744. {ES2RenderTarget*}: delete targetTexture if
// non-null, glDeleteFramebuffers/Renderbuffers (colour
// then depth, shared depth deleted too, quirk), delete
// target. target itself is dereferenced unchecked first
// (quirk: a nullptr payload crashes here).
void RQ_Command_rqTargetDelete(char*& p);
// 0x2667F0. {int32 x, y, w, h}: if x+y+w+h == 0,
// glDisable(GL_SCISSOR_TEST); else glScissor(x, refH-(y+h),
// w, h) + glEnable, refH = currentTarget texture height
// or OS_ScreenGetHeight() when no target is current.
void RQ_Command_rqTargetScissor(char*& p);
// 0x2668A0. {uint32 flags, float color[4], float depth,
// int32 stencil} (28 bytes): glClearColor/Depthf/Stencil
// only when the value differs from the cached curClear*
// (float compare, so NaN always re-issues, quirk), then
// glClear with flags bit0/1/2 mapped to colour/depth/
// stencil bits; other flag bits ignored.
void RQ_Command_rqTargetClear(char*& p);
